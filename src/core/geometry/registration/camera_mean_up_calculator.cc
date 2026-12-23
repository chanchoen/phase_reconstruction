#include "core/geometry/registration/camera_mean_up_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::Vector3d> CameraMeanUpCalculator::Run(
    const std::vector<Eigen::Matrix3d>& rotations_world_from_camera) {
  if (rotations_world_from_camera.empty()) {
    return std::nullopt;
  }
  return Eigen::Vector3d(CalculateSum(rotations_world_from_camera) /
                         static_cast<double>(rotations_world_from_camera.size()));
}

Eigen::Vector3d CameraMeanUpCalculator::CalculateSum(
    const std::vector<Eigen::Matrix3d>& rotations_world_from_camera) {
  Eigen::Vector3d sum = Eigen::Vector3d::Zero();
  for (const Eigen::Matrix3d& world_from_camera : rotations_world_from_camera) {
    sum -= world_from_camera.col(1);
  }
  return sum;
}

}  // namespace phase::core::geometry
