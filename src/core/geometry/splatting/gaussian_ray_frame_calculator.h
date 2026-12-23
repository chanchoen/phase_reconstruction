#ifndef CORE_GEOMETRY_SPLATTING_GAUSSIAN_RAY_FRAME_CALCULATOR_H_
#define CORE_GEOMETRY_SPLATTING_GAUSSIAN_RAY_FRAME_CALCULATOR_H_

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/splat_contribution_row_data.h"

namespace phase::core::geometry {

class GaussianRayFrameCalculator {
 public:
  static domain::splat::SplatContributionRowData Run(const domain::splat::GaussianSet& gaussians,
                                                     const domain::frame::PinholeCamera& camera);

  static constexpr float kMinScale_ = 1e-4f;

 private:
  static constexpr Eigen::Index kRowsPerTask_ = 4096;

  static domain::splat::SplatContributionRowData::RayFrameMatrix CalculateFrames(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_GAUSSIAN_RAY_FRAME_CALCULATOR_H_
