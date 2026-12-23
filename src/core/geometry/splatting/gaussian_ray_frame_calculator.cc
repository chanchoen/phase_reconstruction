#include "core/geometry/splatting/gaussian_ray_frame_calculator.h"

#include <cmath>

#include "wrapped_external/tbb_include.h"

#include "core/geometry/transform/rotation_matrix_calculator.h"

namespace phase::core::geometry {

domain::splat::SplatContributionRowData GaussianRayFrameCalculator::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera) {
  domain::splat::SplatContributionRowData row_data;
  row_data.set_ray_frames(CalculateFrames(gaussians, camera));
  row_data.set_ray_intrinsics(Eigen::Vector4f(camera.fx(), camera.fy(), camera.cx(), camera.cy()));
  return row_data;
}

domain::splat::SplatContributionRowData::RayFrameMatrix GaussianRayFrameCalculator::CalculateFrames(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera) {
  const Eigen::Index count = gaussians.size();
  domain::splat::SplatContributionRowData::RayFrameMatrix frames(
      count, domain::splat::SplatContributionRowData::kRayFrameSize_);
  const Eigen::Matrix3f& camera_rotation = camera.rotation_camera_from_world();
  const Eigen::Vector3f& camera_translation = camera.translation_camera_from_world();
  tbb::parallel_for(
      tbb::blocked_range<Eigen::Index>(0, count, kRowsPerTask_),
      [&gaussians, &camera_rotation, &camera_translation,
       &frames](const tbb::blocked_range<Eigen::Index>& rows) {
        for (Eigen::Index row = rows.begin(); row < rows.end(); ++row) {
          const Eigen::Vector3f mean =
              camera_rotation * gaussians.positions().row(row).transpose() + camera_translation;
          const Eigen::Matrix3f axes =
              camera_rotation *
              RotationMatrixCalculator::Run(gaussians.rotations().row(row).transpose());
          const Eigen::Vector3f scales =
              gaussians.log_scales().row(row).transpose().array().exp().max(kMinScale_);
          const Eigen::Matrix3f inverse =
              axes * scales.array().square().inverse().matrix().asDiagonal() * axes.transpose();
          frames.row(row) << mean.x(), mean.y(), mean.z(), inverse(0, 0), inverse(0, 1),
              inverse(0, 2), inverse(1, 1), inverse(1, 2), inverse(2, 2);
        }
      });
  return frames;
}

}  // namespace phase::core::geometry
