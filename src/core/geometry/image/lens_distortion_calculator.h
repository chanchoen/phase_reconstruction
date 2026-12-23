#ifndef CORE_GEOMETRY_IMAGE_LENS_DISTORTION_CALCULATOR_H_
#define CORE_GEOMETRY_IMAGE_LENS_DISTORTION_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/distorted_camera.h"

namespace phase::core::geometry {

class LensDistortionCalculator {
 public:
  static Eigen::Vector2d Run(const domain::frame::LensDistortion& distortion,
                             const Eigen::Vector2d& undistorted);

  static double RadialFactor(const domain::frame::LensDistortion& distortion, double squared);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_LENS_DISTORTION_CALCULATOR_H_
