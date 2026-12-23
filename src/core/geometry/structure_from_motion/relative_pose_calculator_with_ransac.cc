#include "core/geometry/structure_from_motion/relative_pose_calculator_with_ransac.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

#include "core/geometry/structure_from_motion/ransac_sample_calculator.h"
#include "core/geometry/structure_from_motion/ransac_trial_count_calculator.h"
#include "core/geometry/structure_from_motion/sampson_distance_calculator.h"

namespace phase::core::geometry {

const Eigen::Matrix3d& RelativePose::rotation_second_from_first() const {
  return rotation_second_from_first_;
}

void RelativePose::set_rotation_second_from_first(
    const Eigen::Matrix3d& rotation_second_from_first) {
  rotation_second_from_first_ = rotation_second_from_first;
}

const Eigen::Vector3d& RelativePose::translation_second_from_first() const {
  return translation_second_from_first_;
}

void RelativePose::set_translation_second_from_first(
    const Eigen::Vector3d& translation_second_from_first) {
  translation_second_from_first_ = translation_second_from_first;
}

const std::vector<std::uint8_t>& RelativePose::is_inlier() const {
  return is_inlier_;
}

std::vector<std::uint8_t>& RelativePose::is_inlier() {
  return is_inlier_;
}

void RelativePose::set_is_inlier(const std::vector<std::uint8_t>& is_inlier) {
  is_inlier_ = is_inlier;
}

std::size_t RelativePose::inlier_count() const {
  return inlier_count_;
}

void RelativePose::set_inlier_count(std::size_t inlier_count) {
  inlier_count_ = inlier_count;
}

std::optional<RelativePose> RelativePoseCalculatorWithRansac::Run(const Points& first_points,
                                                                  const Points& second_points,
                                                                  std::uint32_t seed) {
  if (first_points.rows() != second_points.rows() || first_points.rows() < kSampleSize_) {
    return std::nullopt;
  }
  const Hypothesis best = FindBestHypothesis(first_points, second_points, seed);
  if (best.inlier_count < static_cast<std::size_t>(kSampleSize_)) {
    return std::nullopt;
  }
  const std::vector<std::uint8_t> sampled_inliers =
      CalculateInlierMask(best.essential, first_points, second_points);
  const std::optional<Motion> decomposed =
      Decompose(best.essential, first_points, second_points, sampled_inliers);
  if (!decomposed) {
    return std::nullopt;
  }
  const Motion refined = Refine(*decomposed, first_points, second_points, sampled_inliers);
  RelativePose pose;
  pose.set_rotation_second_from_first(refined.rotation);
  pose.set_translation_second_from_first(refined.translation);
  pose.is_inlier() = SelectInliersInFront(
      refined, first_points, second_points,
      CalculateInlierMask(CalculateEssential(refined), first_points, second_points));
  pose.set_inlier_count(
      static_cast<std::size_t>(std::count(pose.is_inlier().begin(), pose.is_inlier().end(), 1)));
  return pose;
}

RelativePoseCalculatorWithRansac::Hypothesis RelativePoseCalculatorWithRansac::FindBestHypothesis(
    const Points& first_points, const Points& second_points, std::uint32_t seed) {
  std::mt19937 generator(seed);
  Hypothesis best;
  std::size_t required_iteration_count = kMaxIterationCount_;
  for (std::size_t iteration = 0; iteration < required_iteration_count; ++iteration) {
    const std::array<Eigen::Index, kSampleSize_> sample =
        RansacSampleCalculator::Run<kSampleSize_>(&generator, first_points.rows());
    EssentialMatrixCalculatorWithFivePoints::Points first_sample;
    EssentialMatrixCalculatorWithFivePoints::Points second_sample;
    for (Eigen::Index member = 0; member < kSampleSize_; ++member) {
      first_sample.row(member) = first_points.row(sample[static_cast<std::size_t>(member)]);
      second_sample.row(member) = second_points.row(sample[static_cast<std::size_t>(member)]);
    }
    for (const auto& essential :
         EssentialMatrixCalculatorWithFivePoints::Run(first_sample, second_sample)) {
      const Hypothesis hypothesis = Score(essential, first_points, second_points);
      if (hypothesis.score > best.score) {
        best = hypothesis;
        required_iteration_count = RansacTrialCountCalculator::Run(
            static_cast<double>(best.inlier_count) / static_cast<double>(first_points.rows()),
            kSampleSize_, kMinIterationCount_, kMaxIterationCount_);
      }
    }
  }
  return best;
}

RelativePoseCalculatorWithRansac::Hypothesis RelativePoseCalculatorWithRansac::Score(
    const Eigen::Matrix3d& essential, const Points& first_points, const Points& second_points) {
  const double squared_threshold = kMaxSampsonDistance_ * kMaxSampsonDistance_;
  Hypothesis hypothesis;
  hypothesis.essential = essential;
  for (Eigen::Index point = 0; point < first_points.rows(); ++point) {
    const double squared_distance =
        CalculateSquaredSampsonDistance(essential, first_points, second_points, point);
    if (squared_distance < squared_threshold) {
      ++hypothesis.inlier_count;
      hypothesis.score += 1.0 - squared_distance / squared_threshold;
    }
  }
  return hypothesis;
}

std::vector<std::uint8_t> RelativePoseCalculatorWithRansac::CalculateInlierMask(
    const Eigen::Matrix3d& essential, const Points& first_points, const Points& second_points) {
  const double squared_threshold = kMaxSampsonDistance_ * kMaxSampsonDistance_;
  std::vector<std::uint8_t> is_inlier(static_cast<std::size_t>(first_points.rows()), 0);
  for (Eigen::Index point = 0; point < first_points.rows(); ++point) {
    is_inlier[static_cast<std::size_t>(point)] =
        CalculateSquaredSampsonDistance(essential, first_points, second_points, point) <
                squared_threshold
            ? 1
            : 0;
  }
  return is_inlier;
}

double RelativePoseCalculatorWithRansac::CalculateSquaredSampsonDistance(
    const Eigen::Matrix3d& essential, const Points& first_points, const Points& second_points,
    Eigen::Index point) {
  return SampsonDistanceCalculator::Run(essential, first_points.row(point).transpose(),
                                        second_points.row(point).transpose())
      .SquaredDistance();
}

std::optional<RelativePoseCalculatorWithRansac::Motion> RelativePoseCalculatorWithRansac::Decompose(
    const Eigen::Matrix3d& essential, const Points& first_points, const Points& second_points,
    const std::vector<std::uint8_t>& is_inlier) {
  const Eigen::JacobiSVD<Eigen::Matrix3d> svd(essential, Eigen::ComputeFullU | Eigen::ComputeFullV);
  Eigen::Matrix3d left = svd.matrixU();
  Eigen::Matrix3d right = svd.matrixV();
  if (left.determinant() < 0.0) {
    left.col(2) *= -1.0;
  }
  if (right.determinant() < 0.0) {
    right.col(2) *= -1.0;
  }
  Eigen::Matrix3d quarter_turn;
  quarter_turn << 0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0;
  const Eigen::Matrix3d rotations[2] = {left * quarter_turn * right.transpose(),
                                        left * quarter_turn.transpose() * right.transpose()};
  const Eigen::Vector3d translations[2] = {left.col(2), -left.col(2)};
  std::optional<Motion> best;
  std::size_t best_count = 0;
  for (const auto& rotation : rotations) {
    for (const auto& translation : translations) {
      Motion motion;
      motion.rotation = rotation;
      motion.translation = translation;
      const std::size_t count = CountPointsInFront(motion, first_points, second_points, is_inlier);
      if (count > best_count) {
        best_count = count;
        best = motion;
      }
    }
  }
  return best;
}

std::size_t RelativePoseCalculatorWithRansac::CountPointsInFront(
    const Motion& motion, const Points& first_points, const Points& second_points,
    const std::vector<std::uint8_t>& is_inlier) {
  std::size_t count = 0;
  for (Eigen::Index point = 0; point < first_points.rows(); ++point) {
    if (is_inlier[static_cast<std::size_t>(point)] != 0 &&
        IsInFront(motion, first_points, second_points, point)) {
      ++count;
    }
  }
  return count;
}

RelativePoseCalculatorWithRansac::Motion RelativePoseCalculatorWithRansac::Refine(
    const Motion& motion, const Points& first_points, const Points& second_points,
    const std::vector<std::uint8_t>& is_inlier) {
  Motion current = motion;
  Eigen::VectorXd residuals =
      CalculateSampsonResiduals(current, first_points, second_points, is_inlier);
  for (std::size_t iteration = 0; iteration < kRefinementIterationCount_; ++iteration) {
    Eigen::Matrix<double, Eigen::Dynamic, kRefinementParameterCount_> jacobian(
        residuals.size(), kRefinementParameterCount_);
    for (Eigen::Index parameter = 0; parameter < jacobian.cols(); ++parameter) {
      RefinementStep step = RefinementStep::Zero();
      step(parameter) = kNumericStep_;
      jacobian.col(parameter) = (CalculateSampsonResiduals(Perturb(current, step), first_points,
                                                           second_points, is_inlier) -
                                 CalculateSampsonResiduals(Perturb(current, -step), first_points,
                                                           second_points, is_inlier)) /
                                (2.0 * kNumericStep_);
    }
    const RefinementStep update =
        (jacobian.transpose() * jacobian).ldlt().solve(-jacobian.transpose() * residuals);
    if (!update.allFinite()) {
      break;
    }
    const Motion candidate = Perturb(current, update);
    const Eigen::VectorXd candidate_residuals =
        CalculateSampsonResiduals(candidate, first_points, second_points, is_inlier);
    if (!(candidate_residuals.squaredNorm() < residuals.squaredNorm())) {
      break;
    }
    current = candidate;
    residuals = candidate_residuals;
  }
  return current;
}

Eigen::VectorXd RelativePoseCalculatorWithRansac::CalculateSampsonResiduals(
    const Motion& motion, const Points& first_points, const Points& second_points,
    const std::vector<std::uint8_t>& is_inlier) {
  const Eigen::Matrix3d essential = CalculateEssential(motion);
  const Eigen::Index inlier_count = std::count(is_inlier.begin(), is_inlier.end(), 1);
  Eigen::VectorXd residuals(inlier_count);
  Eigen::Index row = 0;
  for (Eigen::Index point = 0; point < first_points.rows(); ++point) {
    if (is_inlier[static_cast<std::size_t>(point)] == 0) {
      continue;
    }
    residuals(row) = SampsonDistanceCalculator::Run(essential, first_points.row(point).transpose(),
                                                    second_points.row(point).transpose())
                         .SignedDistance();
    ++row;
  }
  return residuals;
}

RelativePoseCalculatorWithRansac::Motion RelativePoseCalculatorWithRansac::Perturb(
    const Motion& motion, const RefinementStep& step) {
  const Eigen::Vector3d rotation_step = step.head<3>();
  const double angle = rotation_step.norm();
  Motion perturbed;
  perturbed.rotation =
      angle > 0.0
          ? Eigen::Matrix3d(Eigen::AngleAxisd(angle, rotation_step / angle) * motion.rotation)
          : motion.rotation;
  const Eigen::Vector3d seed = std::abs(motion.translation(0)) < std::abs(motion.translation(1))
                                   ? Eigen::Vector3d::UnitX()
                                   : Eigen::Vector3d::UnitY();
  const Eigen::Vector3d tangent_a = motion.translation.cross(seed).normalized();
  const Eigen::Vector3d tangent_b = motion.translation.cross(tangent_a);
  perturbed.translation =
      (motion.translation + step(3) * tangent_a + step(4) * tangent_b).normalized();
  return perturbed;
}

std::vector<std::uint8_t> RelativePoseCalculatorWithRansac::SelectInliersInFront(
    const Motion& motion, const Points& first_points, const Points& second_points,
    const std::vector<std::uint8_t>& is_inlier) {
  std::vector<std::uint8_t> kept = is_inlier;
  for (Eigen::Index point = 0; point < first_points.rows(); ++point) {
    if (kept[static_cast<std::size_t>(point)] != 0 &&
        !IsInFront(motion, first_points, second_points, point)) {
      kept[static_cast<std::size_t>(point)] = 0;
    }
  }
  return kept;
}

bool RelativePoseCalculatorWithRansac::IsInFront(const Motion& motion, const Points& first_points,
                                                 const Points& second_points, Eigen::Index point) {
  const Eigen::Vector3d first(first_points(point, 0), first_points(point, 1), 1.0);
  const Eigen::Vector3d second(second_points(point, 0), second_points(point, 1), 1.0);
  const Eigen::Vector3d rotated = motion.rotation * first;
  const Eigen::Vector3d normal = second.cross(rotated);
  const double squared_norm = normal.squaredNorm();
  if (squared_norm < kMinNormalSquaredNorm_) {
    return false;
  }
  const double first_depth = -normal.dot(second.cross(motion.translation)) / squared_norm;
  const double second_depth = first_depth * rotated(2) + motion.translation(2);
  return first_depth > 0.0 && second_depth > 0.0;
}

Eigen::Matrix3d RelativePoseCalculatorWithRansac::CalculateEssential(const Motion& motion) {
  return CalculateCrossMatrix(motion.translation) * motion.rotation;
}

Eigen::Matrix3d RelativePoseCalculatorWithRansac::CalculateCrossMatrix(
    const Eigen::Vector3d& vector) {
  Eigen::Matrix3d matrix;
  matrix << 0.0, -vector(2), vector(1), vector(2), 0.0, -vector(0), -vector(1), vector(0), 0.0;
  return matrix;
}

}  // namespace phase::core::geometry
