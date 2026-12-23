#include "core/geometry/optimization/scene_scale_calculator_with_camera_extent.h"

#include <algorithm>
#include <cmath>

namespace phase::core::geometry {

float SceneScaleCalculatorWithCameraExtent::Run(
    const std::vector<domain::frame::PinholeCamera>& cameras) {
  if (cameras.empty()) {
    return 1.0f;
  }
  std::vector<Eigen::Vector3d> centers;
  centers.reserve(cameras.size());
  Eigen::Vector3d mean = Eigen::Vector3d::Zero();
  for (const auto& camera : cameras) {
    const Eigen::Vector3d center =
        -(camera.rotation_camera_from_world().cast<double>().transpose() *
          camera.translation_camera_from_world().cast<double>());
    centers.push_back(center);
    mean += center;
  }
  mean /= static_cast<double>(centers.size());
  double extent = 0.0;
  for (const auto& center : centers) {
    extent = std::max(extent, (center - mean).norm());
  }
  if (!std::isfinite(extent) || extent < kMinimumExtent_) {
    return 1.0f;
  }
  return static_cast<float>(extent * kExtentMargin_);
}

}  // namespace phase::core::geometry
