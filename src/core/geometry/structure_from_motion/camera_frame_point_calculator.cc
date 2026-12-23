#include "core/geometry/structure_from_motion/camera_frame_point_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::Vector3d> CameraFramePointCalculator::Run(
    const domain::sfm::SfmReconstruction& reconstruction, std::uint32_t image,
    const Eigen::Vector3d& point) {
  const Eigen::Vector3d in_camera = reconstruction.rotations_camera_from_world()[image] * point +
                                    reconstruction.translations_camera_from_world()
                                        .row(static_cast<Eigen::Index>(image))
                                        .transpose();
  if (!(in_camera(2) > kMinDepth_)) {
    return std::nullopt;
  }
  return in_camera;
}

}  // namespace phase::core::geometry
