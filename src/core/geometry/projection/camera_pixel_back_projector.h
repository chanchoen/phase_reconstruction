#ifndef CORE_GEOMETRY_PROJECTION_CAMERA_PIXEL_BACK_PROJECTOR_H_
#define CORE_GEOMETRY_PROJECTION_CAMERA_PIXEL_BACK_PROJECTOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

class CameraPixelBackProjector {
 public:
  static Eigen::Vector3f Run(const domain::frame::PinholeCamera& camera, Eigen::Index column,
                             Eigen::Index row, float depth);

 private:
  static constexpr float kPixelCenter_ = 0.5f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_PROJECTION_CAMERA_PIXEL_BACK_PROJECTOR_H_
