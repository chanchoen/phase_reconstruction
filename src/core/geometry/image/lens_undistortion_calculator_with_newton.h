#ifndef CORE_GEOMETRY_IMAGE_LENS_UNDISTORTION_CALCULATOR_WITH_NEWTON_H_
#define CORE_GEOMETRY_IMAGE_LENS_UNDISTORTION_CALCULATOR_WITH_NEWTON_H_

#include <optional>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/distorted_camera.h"

namespace phase::core::geometry {

class LensUndistortionCalculatorWithNewton {
 public:
  static std::optional<Eigen::Vector2d> Run(const domain::frame::LensDistortion& distortion,
                                            const Eigen::Vector2d& distorted);

 private:
  static std::optional<Eigen::Vector2d> SolveRadialTangential(
      const domain::frame::LensDistortion& distortion, const Eigen::Vector2d& distorted);
  static std::optional<Eigen::Vector2d> SolveFisheye(
      const domain::frame::LensDistortion& distortion, const Eigen::Vector2d& distorted);
  static Eigen::Matrix2d RadialTangentialJacobian(const domain::frame::LensDistortion& distortion,
                                                  const Eigen::Vector2d& point);

  static constexpr int kMaxIterations_ = 50;
  static constexpr int kMaxStepHalvings_ = 20;
  static constexpr double kResidualTolerance_ = 1e-12;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_LENS_UNDISTORTION_CALCULATOR_WITH_NEWTON_H_
