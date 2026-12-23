#ifndef CORE_GEOMETRY_OPTIMIZATION_SCENE_SCALE_CALCULATOR_WITH_CAMERA_EXTENT_H_
#define CORE_GEOMETRY_OPTIMIZATION_SCENE_SCALE_CALCULATOR_WITH_CAMERA_EXTENT_H_

#include <vector>

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class SceneScaleCalculatorWithCameraExtent {
 public:
  static float Run(const std::vector<domain::frame::PinholeCamera>& cameras);

 private:
  static constexpr double kExtentMargin_ = 1.1;
  static constexpr double kMinimumExtent_ = 1e-6;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_OPTIMIZATION_SCENE_SCALE_CALCULATOR_WITH_CAMERA_EXTENT_H_
