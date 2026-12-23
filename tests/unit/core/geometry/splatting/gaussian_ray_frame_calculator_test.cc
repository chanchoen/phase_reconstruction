#include "core/geometry/splatting/gaussian_ray_frame_calculator.h"

#include <gtest/gtest.h>

#include <cmath>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/surface_point_gaussian_set_generator.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

static domain::splat::GaussianSet FlatGaussianTiltedAboutY(float tilt) {
  Eigen::MatrixXf center(1, 3);
  center << 0.0f, 0.0f, 2.0f;
  domain::splat::GaussianSet gaussians = SurfacePointGaussianSetGenerator::Run(
      center, SurfacePointGaussianSetGenerator::ColorMatrix(), 0.2f);
  gaussians.log_scales()(0, 2) = std::log(1e-3f);
  gaussians.rotations().row(0) << std::cos(0.5f * tilt), 0.0f, std::sin(0.5f * tilt), 0.0f;
  return gaussians;
}

TEST(GaussianRayFrameCalculator, GivesEachGaussianItsCameraCentreAndInverseCovariance) {
  constexpr float kTilt = 0.6f;
  domain::frame::PinholeCamera camera;
  camera.set_fx(100.0f);
  camera.set_fy(110.0f);
  camera.set_cx(32.0f);
  camera.set_cy(24.0f);
  const domain::splat::SplatContributionRowData row_data =
      GaussianRayFrameCalculator::Run(FlatGaussianTiltedAboutY(kTilt), camera);
  ASSERT_TRUE(row_data.HasRayFrames());
  const domain::splat::SplatContributionRowData::RayFrameMatrix& frames = row_data.ray_frames();
  ASSERT_EQ(frames.rows(), 1);
  EXPECT_NEAR(frames(0, 2), 2.0f, 1e-6f) << "the centre lies two units in front of the camera";
  const Eigen::Vector3f normal(std::sin(kTilt), 0.0f, std::cos(kTilt));
  Eigen::Matrix3f inverse;
  inverse << frames(0, 3), frames(0, 4), frames(0, 5), frames(0, 4), frames(0, 6), frames(0, 7),
      frames(0, 5), frames(0, 7), frames(0, 8);
  EXPECT_GT(normal.dot(inverse * normal), 1e5f) << "the thin axis is the plane normal";
  EXPECT_EQ(row_data.ray_intrinsics(), Eigen::Vector4f(100.0f, 110.0f, 32.0f, 24.0f));
}

}  // namespace phase::core::geometry
