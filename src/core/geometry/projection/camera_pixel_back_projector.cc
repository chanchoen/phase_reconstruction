#include "core/geometry/projection/camera_pixel_back_projector.h"

namespace phase::core::geometry {

Eigen::Vector3f CameraPixelBackProjector::Run(const domain::frame::PinholeCamera& camera,
                                              Eigen::Index column, Eigen::Index row, float depth) {
  return Eigen::Vector3f(
      depth * (static_cast<float>(column) + kPixelCenter_ - camera.cx()) / camera.fx(),
      depth * (static_cast<float>(row) + kPixelCenter_ - camera.cy()) / camera.fy(), depth);
}

}  // namespace phase::core::geometry
