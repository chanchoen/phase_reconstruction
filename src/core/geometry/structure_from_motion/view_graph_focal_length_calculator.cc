#include "core/geometry/structure_from_motion/view_graph_focal_length_calculator.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace phase::core::geometry {

std::vector<domain::frame::SparseCamera> ViewGraphFocalLengthCalculator::Run(
    const domain::sfm::ViewGraph& graph) {
  const std::vector<PairConstraint> constraints = CalculateConstraints(graph);
  return WriteFocalLengths(graph, CalculateFocalLengths(graph, constraints));
}

std::vector<ViewGraphFocalLengthCalculator::PairConstraint>
ViewGraphFocalLengthCalculator::CalculateConstraints(const domain::sfm::ViewGraph& graph) {
  std::vector<PairConstraint> constraints;
  for (const auto& pair : graph.pairs()) {
    const std::size_t first_camera = graph.images()[pair.first_image()].camera_index();
    const std::size_t second_camera = graph.images()[pair.second_image()].camera_index();
    if (!pair.is_valid() || pair.fundamental().squaredNorm() < kMinSquaredNorm_ ||
        !graph.cameras()[first_camera].IsPinholeFamily() ||
        !graph.cameras()[second_camera].IsPinholeFamily() ||
        (pair.configuration() != domain::sfm::TwoViewConfiguration::kUncalibrated &&
         pair.configuration() != domain::sfm::TwoViewConfiguration::kCalibrated)) {
      continue;
    }
    PairConstraint constraint;
    constraint.first_camera = first_camera;
    constraint.second_camera = second_camera;
    constraint.folded_fundamental =
        CalculatePrincipalPointShift(graph.cameras()[second_camera]).transpose() *
        pair.fundamental() * CalculatePrincipalPointShift(graph.cameras()[first_camera]);
    constraint.folded_fundamental /= constraint.folded_fundamental.norm();
    constraints.push_back(constraint);
  }
  return constraints;
}

Eigen::Matrix3d ViewGraphFocalLengthCalculator::CalculatePrincipalPointShift(
    const domain::frame::SparseCamera& camera) {
  const std::size_t focal_count = camera.FocalCount();
  Eigen::Matrix3d shift = Eigen::Matrix3d::Identity();
  shift(0, 2) = camera.params()[focal_count];
  shift(1, 2) = camera.params()[focal_count + 1];
  return shift;
}

std::vector<double> ViewGraphFocalLengthCalculator::CalculateFocalLengths(
    const domain::sfm::ViewGraph& graph, const std::vector<PairConstraint>& constraints) {
  std::vector<double> focal_lengths = ReadFocalLengths(graph.cameras());
  for (std::size_t round = 0; round < kMaxRoundCount_; ++round) {
    double largest_change = 0.0;
    for (std::size_t camera = 0; camera < focal_lengths.size(); ++camera) {
      if (!IsEstimated(graph, camera)) {
        continue;
      }
      const double focal_length = MinimizeFocalLength(camera, constraints, focal_lengths);
      largest_change =
          std::max(largest_change, std::abs(focal_length / focal_lengths[camera] - 1.0));
      focal_lengths[camera] = focal_length;
    }
    if (largest_change < kRelativeTolerance_) {
      break;
    }
  }
  return focal_lengths;
}

std::vector<double> ViewGraphFocalLengthCalculator::ReadFocalLengths(
    const std::vector<domain::frame::SparseCamera>& cameras) {
  std::vector<double> focal_lengths(cameras.size(), 1.0);
  for (std::size_t camera = 0; camera < cameras.size(); ++camera) {
    if (cameras[camera].IsPinholeFamily()) {
      focal_lengths[camera] = cameras[camera].MeanFocalLength();
    }
  }
  return focal_lengths;
}

bool ViewGraphFocalLengthCalculator::IsEstimated(const domain::sfm::ViewGraph& graph,
                                                 std::size_t camera) {
  return graph.camera_has_prior_focal_length()[camera] == 0 &&
         graph.cameras()[camera].IsPinholeFamily();
}

double ViewGraphFocalLengthCalculator::MinimizeFocalLength(
    std::size_t camera, const std::vector<PairConstraint>& constraints,
    const std::vector<double>& focal_lengths) {
  const double log_lower = std::log(focal_lengths[camera] * kLowerRatio_);
  const double log_step =
      std::log(kUpperRatio_ / kLowerRatio_) / static_cast<double>(kGridSize_ - 1);
  std::size_t best_sample = 0;
  double best_cost = CalculateCost(camera, std::exp(log_lower), constraints, focal_lengths);
  for (std::size_t sample = 1; sample < kGridSize_; ++sample) {
    const double cost =
        CalculateCost(camera, std::exp(log_lower + log_step * static_cast<double>(sample)),
                      constraints, focal_lengths);
    if (cost < best_cost) {
      best_sample = sample;
      best_cost = cost;
    }
  }
  if (!(best_cost > 0.0)) {
    return focal_lengths[camera];
  }
  double lower = log_lower + log_step * (static_cast<double>(best_sample) - 1.0);
  double upper = log_lower + log_step * (static_cast<double>(best_sample) + 1.0);
  const double section = 1.0 / std::numbers::phi;
  for (std::size_t iteration = 0; iteration < kGoldenSectionIterationCount_; ++iteration) {
    const double inner_lower = upper - section * (upper - lower);
    const double inner_upper = lower + section * (upper - lower);
    if (CalculateCost(camera, std::exp(inner_lower), constraints, focal_lengths) <
        CalculateCost(camera, std::exp(inner_upper), constraints, focal_lengths)) {
      upper = inner_upper;
    } else {
      lower = inner_lower;
    }
  }
  return std::exp(0.5 * (lower + upper));
}

double ViewGraphFocalLengthCalculator::CalculateCost(std::size_t camera, double focal_length,
                                                     const std::vector<PairConstraint>& constraints,
                                                     const std::vector<double>& focal_lengths) {
  const double squared_scale = kCauchyScale_ * kCauchyScale_;
  double cost = 0.0;
  for (const auto& constraint : constraints) {
    if (constraint.first_camera != camera && constraint.second_camera != camera) {
      continue;
    }
    const double first_focal_length =
        constraint.first_camera == camera ? focal_length : focal_lengths[constraint.first_camera];
    const double second_focal_length =
        constraint.second_camera == camera ? focal_length : focal_lengths[constraint.second_camera];
    cost += std::log1p(CalculateSquaredEssentialResidual(constraint.folded_fundamental,
                                                         first_focal_length, second_focal_length) /
                       squared_scale);
  }
  return cost;
}

double ViewGraphFocalLengthCalculator::CalculateSquaredEssentialResidual(
    const Eigen::Matrix3d& folded_fundamental, double first_focal_length,
    double second_focal_length) {
  const Eigen::Matrix3d essential =
      Eigen::Vector3d(second_focal_length, second_focal_length, 1.0).asDiagonal() *
      folded_fundamental *
      Eigen::Vector3d(first_focal_length, first_focal_length, 1.0).asDiagonal();
  const Eigen::Matrix3d gram = essential * essential.transpose();
  const double trace = gram.trace();
  if (!(trace * trace > kMinSquaredNorm_)) {
    return 0.0;
  }
  return std::max(0.0, 2.0 * (gram * gram).trace() / (trace * trace) - 1.0);
}

std::vector<domain::frame::SparseCamera> ViewGraphFocalLengthCalculator::WriteFocalLengths(
    const domain::sfm::ViewGraph& graph, const std::vector<double>& focal_lengths) {
  std::vector<domain::frame::SparseCamera> cameras = graph.cameras();
  for (std::size_t camera = 0; camera < cameras.size(); ++camera) {
    if (IsEstimated(graph, camera)) {
      WriteFocalLength(focal_lengths[camera], &cameras[camera]);
    }
  }
  return cameras;
}

void ViewGraphFocalLengthCalculator::WriteFocalLength(double focal_length,
                                                      domain::frame::SparseCamera* camera) {
  const double scale = focal_length / camera->MeanFocalLength();
  for (std::size_t index = 0; index < camera->FocalCount(); ++index) {
    camera->params()[index] *= scale;
  }
}

}  // namespace phase::core::geometry
