#ifndef CORE_GEOMETRY_REGISTRATION_CAMERA_MEAN_UP_CALCULATOR_H_
#define CORE_GEOMETRY_REGISTRATION_CAMERA_MEAN_UP_CALCULATOR_H_

#include <optional>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class CameraMeanUpCalculator {
 public:
  static std::optional<Eigen::Vector3d> Run(
      const std::vector<Eigen::Matrix3d>& rotations_world_from_camera);
  static Eigen::Vector3d CalculateSum(
      const std::vector<Eigen::Matrix3d>& rotations_world_from_camera);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_REGISTRATION_CAMERA_MEAN_UP_CALCULATOR_H_
