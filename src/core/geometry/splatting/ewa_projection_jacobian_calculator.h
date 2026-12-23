#ifndef CORE_GEOMETRY_SPLATTING_EWA_PROJECTION_JACOBIAN_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_EWA_PROJECTION_JACOBIAN_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class EwaProjectionJacobianCalculator {
 public:
  static Eigen::Matrix<float, 2, 3> Run(const Eigen::Vector3f& point_camera,
                                        const domain::frame::PinholeCamera& camera,
                                        float frustum_margin);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_EWA_PROJECTION_JACOBIAN_CALCULATOR_H_
