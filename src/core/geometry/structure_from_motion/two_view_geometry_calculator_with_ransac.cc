#include "core/geometry/structure_from_motion/two_view_geometry_calculator_with_ransac.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

#include "core/geometry/structure_from_motion/ransac_sample_calculator.h"
#include "core/geometry/structure_from_motion/ransac_trial_count_calculator.h"
#include "core/geometry/structure_from_motion/sampson_distance_calculator.h"

namespace phase::core::geometry {

domain::sfm::TwoViewConfiguration TwoViewGeometry::configuration() const {
  return configuration_;
}

void TwoViewGeometry::set_configuration(domain::sfm::TwoViewConfiguration configuration) {
  configuration_ = configuration;
}

const Eigen::Matrix3d& TwoViewGeometry::fundamental() const {
  return fundamental_;
}

void TwoViewGeometry::set_fundamental(const Eigen::Matrix3d& fundamental) {
  fundamental_ = fundamental;
}

const Eigen::Matrix3d& TwoViewGeometry::homography() const {
  return homography_;
}

void TwoViewGeometry::set_homography(const Eigen::Matrix3d& homography) {
  homography_ = homography;
}

const std::vector<std::uint8_t>& TwoViewGeometry::is_inlier() const {
  return is_inlier_;
}

std::vector<std::uint8_t>& TwoViewGeometry::is_inlier() {
  return is_inlier_;
}

void TwoViewGeometry::set_is_inlier(const std::vector<std::uint8_t>& is_inlier) {
  is_inlier_ = is_inlier;
}

std::size_t TwoViewGeometry::inlier_count() const {
  return inlier_count_;
}

void TwoViewGeometry::set_inlier_count(std::size_t inlier_count) {
  inlier_count_ = inlier_count;
}

TwoViewGeometry TwoViewGeometryCalculatorWithRansac::Run(const Points& first_points,
                                                         const Points& second_points,
                                                         std::uint32_t seed) {
  TwoViewGeometry geometry;
  const std::size_t point_count = static_cast<std::size_t>(first_points.rows());
  geometry.is_inlier().assign(point_count, 0);
  if (first_points.rows() != second_points.rows() || point_count < kMinInlierCount_) {
    return geometry;
  }
  const Model fundamental =
      FindBestModel<FundamentalEstimator>(first_points, second_points, kMinInlierRatio_, seed);
  const double homography_inlier_ratio = std::max(
      kMinInlierRatio_, kMaxHomographyInlierRatio_ * static_cast<double>(fundamental.inlier_count) /
                            static_cast<double>(point_count));
  const Model homography = FindBestModel<HomographyEstimator>(
      first_points, second_points, homography_inlier_ratio, seed + kHomographySeedOffset_);
  geometry.set_fundamental(fundamental.matrix);
  geometry.set_homography(homography.matrix);
  if (fundamental.inlier_count < kMinInlierCount_ && homography.inlier_count < kMinInlierCount_) {
    return geometry;
  }
  const bool is_planar = static_cast<double>(homography.inlier_count) >
                         kMaxHomographyInlierRatio_ * static_cast<double>(fundamental.inlier_count);
  if (is_planar && homography.inlier_count >= fundamental.inlier_count) {
    geometry.is_inlier() =
        CalculateInlierMask<HomographyEstimator>(homography.matrix, first_points, second_points);
    geometry.set_inlier_count(homography.inlier_count);
  } else {
    geometry.is_inlier() =
        CalculateInlierMask<FundamentalEstimator>(fundamental.matrix, first_points, second_points);
    geometry.set_inlier_count(fundamental.inlier_count);
  }
  geometry.set_configuration(is_planar ? domain::sfm::TwoViewConfiguration::kPlanarOrPanoramic
                                       : domain::sfm::TwoViewConfiguration::kUncalibrated);
  return geometry;
}

template <typename Estimator>
TwoViewGeometryCalculatorWithRansac::Model TwoViewGeometryCalculatorWithRansac::FindBestModel(
    const Points& first_points, const Points& second_points, double min_inlier_ratio,
    std::uint32_t seed) {
  Model best;
  const Eigen::Index point_count = first_points.rows();
  if (point_count < Estimator::kSampleSize_) {
    return best;
  }
  std::mt19937 generator(seed);
  const std::size_t max_trial_count = RansacTrialCountCalculator::Run(
      min_inlier_ratio, Estimator::kSampleSize_, kMinTrialCount_, kMaxTrialCount_);
  std::size_t required_trial_count = max_trial_count;
  Points first_sample(Estimator::kSampleSize_, 2);
  Points second_sample(Estimator::kSampleSize_, 2);
  for (std::size_t trial = 0; trial < required_trial_count; ++trial) {
    const std::array<Eigen::Index, Estimator::kSampleSize_> sample =
        RansacSampleCalculator::Run<Estimator::kSampleSize_>(&generator, point_count);
    for (Eigen::Index member = 0; member < Estimator::kSampleSize_; ++member) {
      first_sample.row(member) = first_points.row(sample[static_cast<std::size_t>(member)]);
      second_sample.row(member) = second_points.row(sample[static_cast<std::size_t>(member)]);
    }
    for (const auto& matrix : Estimator::Solve(first_sample, second_sample)) {
      const Model candidate = Score<Estimator>(matrix, first_points, second_points, best.cost);
      if (candidate.cost < best.cost) {
        best = RefineLocally<Estimator>(candidate, first_points, second_points);
        required_trial_count = RansacTrialCountCalculator::Run(
            static_cast<double>(best.inlier_count) / static_cast<double>(point_count),
            Estimator::kSampleSize_, kMinTrialCount_, max_trial_count);
      }
    }
  }
  return best;
}

template <typename Estimator>
TwoViewGeometryCalculatorWithRansac::Model TwoViewGeometryCalculatorWithRansac::Score(
    const Eigen::Matrix3d& matrix, const Points& first_points, const Points& second_points,
    double max_cost) {
  const double squared_threshold = kMaxErrorPixels_ * kMaxErrorPixels_;
  Model model;
  model.matrix = matrix;
  model.cost = 0.0;
  for (Eigen::Index point = 0; point < first_points.rows(); ++point) {
    const double squared_error =
        Estimator::CalculateSquaredError(matrix, first_points, second_points, point);
    if (squared_error < squared_threshold) {
      ++model.inlier_count;
      model.cost += squared_error;
    } else {
      model.cost += squared_threshold;
    }
    if (model.cost >= max_cost) {
      model.cost = std::numeric_limits<double>::infinity();
      return model;
    }
  }
  return model;
}

template <typename Estimator>
TwoViewGeometryCalculatorWithRansac::Model TwoViewGeometryCalculatorWithRansac::RefineLocally(
    const Model& model, const Points& first_points, const Points& second_points) {
  Model best = model;
  for (std::size_t iteration = 0; iteration < kLocalRefinementCount_; ++iteration) {
    if (best.inlier_count < static_cast<std::size_t>(Estimator::kRefitSize_)) {
      break;
    }
    const std::vector<std::uint8_t> is_inlier =
        CalculateInlierMask<Estimator>(best.matrix, first_points, second_points);
    const std::optional<Eigen::Matrix3d> refit =
        Estimator::Refit(SelectRows(first_points, is_inlier, best.inlier_count),
                         SelectRows(second_points, is_inlier, best.inlier_count));
    if (!refit) {
      break;
    }
    const Model candidate = Score<Estimator>(*refit, first_points, second_points, best.cost);
    if (!(candidate.cost < best.cost)) {
      break;
    }
    best = candidate;
  }
  return best;
}

template <typename Estimator>
std::vector<std::uint8_t> TwoViewGeometryCalculatorWithRansac::CalculateInlierMask(
    const Eigen::Matrix3d& matrix, const Points& first_points, const Points& second_points) {
  const double squared_threshold = kMaxErrorPixels_ * kMaxErrorPixels_;
  std::vector<std::uint8_t> is_inlier(static_cast<std::size_t>(first_points.rows()), 0);
  for (Eigen::Index point = 0; point < first_points.rows(); ++point) {
    is_inlier[static_cast<std::size_t>(point)] =
        Estimator::CalculateSquaredError(matrix, first_points, second_points, point) <
                squared_threshold
            ? 1
            : 0;
  }
  return is_inlier;
}

TwoViewGeometryCalculatorWithRansac::Points TwoViewGeometryCalculatorWithRansac::SelectRows(
    const Points& points, const std::vector<std::uint8_t>& is_selected,
    std::size_t selected_count) {
  Points selected(static_cast<Eigen::Index>(selected_count), 2);
  Eigen::Index next = 0;
  for (Eigen::Index point = 0; point < points.rows() && next < selected.rows(); ++point) {
    if (is_selected[static_cast<std::size_t>(point)] != 0) {
      selected.row(next) = points.row(point);
      ++next;
    }
  }
  return selected;
}

std::vector<Eigen::Matrix3d> TwoViewGeometryCalculatorWithRansac::FundamentalEstimator::Solve(
    const Points& first_sample, const Points& second_sample) {
  return FundamentalMatrixCalculatorWithSevenPoints::Run(first_sample, second_sample);
}

std::optional<Eigen::Matrix3d> TwoViewGeometryCalculatorWithRansac::FundamentalEstimator::Refit(
    const Points& first_points, const Points& second_points) {
  return FundamentalMatrixCalculatorWithEightPoints::Run(first_points, second_points);
}

double TwoViewGeometryCalculatorWithRansac::FundamentalEstimator::CalculateSquaredError(
    const Eigen::Matrix3d& fundamental, const Points& first_points, const Points& second_points,
    Eigen::Index point) {
  const SampsonDistance distance = SampsonDistanceCalculator::Run(
      fundamental, first_points.row(point).transpose(), second_points.row(point).transpose());
  return distance.IsDegenerate() ? std::numeric_limits<double>::infinity()
                                 : distance.SquaredDistance();
}

std::vector<Eigen::Matrix3d> TwoViewGeometryCalculatorWithRansac::HomographyEstimator::Solve(
    const Points& first_sample, const Points& second_sample) {
  const std::optional<Eigen::Matrix3d> homography =
      HomographyCalculatorWithDirectLinearTransform::Run(first_sample, second_sample);
  return homography ? std::vector<Eigen::Matrix3d>{*homography} : std::vector<Eigen::Matrix3d>();
}

std::optional<Eigen::Matrix3d> TwoViewGeometryCalculatorWithRansac::HomographyEstimator::Refit(
    const Points& first_points, const Points& second_points) {
  return HomographyCalculatorWithDirectLinearTransform::Run(first_points, second_points);
}

double TwoViewGeometryCalculatorWithRansac::HomographyEstimator::CalculateSquaredError(
    const Eigen::Matrix3d& homography, const Points& first_points, const Points& second_points,
    Eigen::Index point) {
  const Eigen::Vector3d mapped =
      homography * Eigen::Vector3d(first_points(point, 0), first_points(point, 1), 1.0);
  if (std::abs(mapped.z()) < kMinHomogeneousScale_) {
    return std::numeric_limits<double>::infinity();
  }
  const double error_x = mapped.x() / mapped.z() - second_points(point, 0);
  const double error_y = mapped.y() / mapped.z() - second_points(point, 1);
  return error_x * error_x + error_y * error_y;
}

}  // namespace phase::core::geometry
