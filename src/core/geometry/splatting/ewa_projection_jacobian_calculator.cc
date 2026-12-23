#include "core/geometry/splatting/ewa_projection_jacobian_calculator.h"

#include "core/geometry/splatting/clamped_ray_slope_calculator.h"

namespace phase::core::geometry {

Eigen::Matrix<float, 2, 3> EwaProjectionJacobianCalculator::Run(
    const Eigen::Vector3f& point_camera, const domain::frame::PinholeCamera& camera,
    float frustum_margin) {
  const float depth = point_camera.z();
  const float slope_x = ClampedRaySlopeCalculator::Run(point_camera.x() / depth, camera.cx(),
                                                       camera.fx(), camera.width(), frustum_margin)
                            .slope();
  const float slope_y = ClampedRaySlopeCalculator::Run(point_camera.y() / depth, camera.cy(),
                                                       camera.fy(), camera.height(), frustum_margin)
                            .slope();

  Eigen::Matrix<float, 2, 3> jacobian;
  jacobian << camera.fx() / depth, 0.0f, -camera.fx() * slope_x / depth, 0.0f, camera.fy() / depth,
      -camera.fy() * slope_y / depth;
  return jacobian;
}

}  // namespace phase::core::geometry
