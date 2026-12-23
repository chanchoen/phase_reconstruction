#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_CAMERA_FRAME_POINT_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_CAMERA_FRAME_POINT_CALCULATOR_H_

#include <cstdint>
#include <optional>

#include "domain/sfm/sfm_reconstruction.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class CameraFramePointCalculator {
 public:
  static std::optional<Eigen::Vector3d> Run(const domain::sfm::SfmReconstruction& reconstruction,
                                            std::uint32_t image, const Eigen::Vector3d& point);

 private:
  static constexpr double kMinDepth_ = 1e-10;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_CAMERA_FRAME_POINT_CALCULATOR_H_
