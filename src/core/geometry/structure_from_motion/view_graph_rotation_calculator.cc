#include "core/geometry/structure_from_motion/view_graph_rotation_calculator.h"

#include <numbers>

#include "core/geometry/structure_from_motion/largest_view_graph_component_calculator.h"
#include "core/geometry/structure_from_motion/rotation_averaging_calculator.h"

namespace phase::core::geometry {

const std::vector<Eigen::Matrix3d>& ViewGraphRotations::rotations_camera_from_world() const {
  return rotations_camera_from_world_;
}

std::vector<Eigen::Matrix3d>& ViewGraphRotations::rotations_camera_from_world() {
  return rotations_camera_from_world_;
}

void ViewGraphRotations::set_rotations_camera_from_world(
    const std::vector<Eigen::Matrix3d>& rotations_camera_from_world) {
  rotations_camera_from_world_ = rotations_camera_from_world;
}

const std::vector<std::uint8_t>& ViewGraphRotations::is_registered() const {
  return is_registered_;
}

std::vector<std::uint8_t>& ViewGraphRotations::is_registered() {
  return is_registered_;
}

void ViewGraphRotations::set_is_registered(const std::vector<std::uint8_t>& is_registered) {
  is_registered_ = is_registered;
}

const std::vector<std::uint8_t>& ViewGraphRotations::is_valid_pair() const {
  return is_valid_pair_;
}

std::vector<std::uint8_t>& ViewGraphRotations::is_valid_pair() {
  return is_valid_pair_;
}

void ViewGraphRotations::set_is_valid_pair(const std::vector<std::uint8_t>& is_valid_pair) {
  is_valid_pair_ = is_valid_pair;
}

ViewGraphRotations ViewGraphRotationCalculator::Run(const domain::sfm::ViewGraph& graph) {
  ViewGraphRotations result;
  result.is_valid_pair() = ReadPairValidity(graph);
  result.is_registered() = RestrictToLargestComponent(graph, &result.is_valid_pair());
  for (std::size_t round = 0; round < kRoundCount_; ++round) {
    result.rotations_camera_from_world() =
        RotationAveragingCalculator::Run(graph, result.is_valid_pair(), result.is_registered());
    RejectInconsistentPairs(graph, result.rotations_camera_from_world(), &result.is_valid_pair());
    result.is_registered() = RestrictToLargestComponent(graph, &result.is_valid_pair());
  }
  return result;
}

std::vector<std::uint8_t> ViewGraphRotationCalculator::ReadPairValidity(
    const domain::sfm::ViewGraph& graph) {
  std::vector<std::uint8_t> is_valid_pair;
  is_valid_pair.reserve(graph.pairs().size());
  for (const auto& pair : graph.pairs()) {
    is_valid_pair.push_back(pair.is_valid() ? 1 : 0);
  }
  return is_valid_pair;
}

std::vector<std::uint8_t> ViewGraphRotationCalculator::RestrictToLargestComponent(
    const domain::sfm::ViewGraph& graph, std::vector<std::uint8_t>* is_valid_pair) {
  const std::vector<std::uint8_t> is_registered =
      LargestViewGraphComponentCalculator::Run(graph, *is_valid_pair);
  const std::vector<domain::sfm::ViewGraphPair>& pairs = graph.pairs();
  for (std::size_t pair = 0; pair < pairs.size(); ++pair) {
    if (is_registered[pairs[pair].first_image()] == 0 ||
        is_registered[pairs[pair].second_image()] == 0) {
      (*is_valid_pair)[pair] = 0;
    }
  }
  return is_registered;
}

void ViewGraphRotationCalculator::RejectInconsistentPairs(
    const domain::sfm::ViewGraph& graph, const std::vector<Eigen::Matrix3d>& rotations,
    std::vector<std::uint8_t>* is_valid_pair) {
  const double max_error = kMaxRotationErrorDegrees_ * std::numbers::pi / 180.0;
  const std::vector<domain::sfm::ViewGraphPair>& pairs = graph.pairs();
  for (std::size_t pair = 0; pair < pairs.size(); ++pair) {
    if ((*is_valid_pair)[pair] == 0) {
      continue;
    }
    const Eigen::AngleAxisd error(rotations[pairs[pair].second_image()].transpose() *
                                  pairs[pair].rotation_second_from_first() *
                                  rotations[pairs[pair].first_image()]);
    if (error.angle() > max_error) {
      (*is_valid_pair)[pair] = 0;
    }
  }
}

}  // namespace phase::core::geometry
