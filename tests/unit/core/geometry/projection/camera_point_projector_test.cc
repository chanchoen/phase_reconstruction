#include "core/geometry/projection/camera_point_projector.h"

#include <gtest/gtest.h>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"

namespace phase::core::geometry {

static domain::frame::PinholeCamera MakeCameraLookingAlongWorldX(
    const Eigen::Vector3f& camera_center_world) {
  domain::frame::PinholeCamera camera;
  camera.set_width(640);
  camera.set_height(480);
  camera.set_fx(500.0f);
  camera.set_fy(400.0f);
  camera.set_cx(320.0f);
  camera.set_cy(240.0f);
  camera.rotation_camera_from_world() << 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f;
  camera.translation_camera_from_world() =
      -camera.rotation_camera_from_world() * camera_center_world;
  return camera;
}

TEST(CameraPointProjector, TestCameraRotationIsProper) {
  const domain::frame::PinholeCamera camera = MakeCameraLookingAlongWorldX(Eigen::Vector3f::Zero());
  EXPECT_NEAR(camera.rotation_camera_from_world().determinant(), 1.0f, 1e-6f);
}

TEST(CameraPointProjector, PointStraightAheadProjectsToPrincipalPoint) {
  constexpr float kTolerance = 1e-4f;
  const Eigen::Vector3f center(2.0f, -1.0f, 1.5f);
  const domain::frame::PinholeCamera camera = MakeCameraLookingAlongWorldX(center);
  const CameraPointProjection projection =
      CameraPointProjector::Run(center + Eigen::Vector3f(1.0f, 0.0f, 0.0f), camera);
  ASSERT_TRUE(projection.is_in_front());
  EXPECT_TRUE(projection.point_camera().isApprox(Eigen::Vector3f(0.0f, 0.0f, 1.0f), kTolerance));
  EXPECT_NEAR(projection.pixel().x(), camera.cx(), kTolerance);
  EXPECT_NEAR(projection.pixel().y(), camera.cy(), kTolerance);
}

TEST(CameraPointProjector, WorldRightAndDownMapToImageRightAndDown) {
  constexpr float kTolerance = 1e-4f;
  const Eigen::Vector3f center(0.0f, 0.0f, 1.5f);
  const domain::frame::PinholeCamera camera = MakeCameraLookingAlongWorldX(center);

  const CameraPointProjection right =
      CameraPointProjector::Run(center + Eigen::Vector3f(2.0f, -0.2f, 0.0f), camera);
  ASSERT_TRUE(right.is_in_front());
  EXPECT_NEAR(right.pixel().x(), 320.0f + 500.0f * 0.1f, kTolerance);
  EXPECT_NEAR(right.pixel().y(), 240.0f, kTolerance);

  const CameraPointProjection down =
      CameraPointProjector::Run(center + Eigen::Vector3f(2.0f, 0.0f, -0.4f), camera);
  ASSERT_TRUE(down.is_in_front());
  EXPECT_NEAR(down.pixel().x(), 320.0f, kTolerance);
  EXPECT_NEAR(down.pixel().y(), 240.0f + 400.0f * 0.2f, kTolerance);
}

TEST(CameraPointProjector, GeneralPointMatchesHandComputedPinhole) {
  constexpr float kTolerance = 1e-4f;
  const Eigen::Vector3f center(1.0f, 2.0f, 3.0f);
  const domain::frame::PinholeCamera camera = MakeCameraLookingAlongWorldX(center);
  const Eigen::Vector3f offset_world(4.0f, 0.5f, -1.0f);
  const CameraPointProjection projection = CameraPointProjector::Run(center + offset_world, camera);
  ASSERT_TRUE(projection.is_in_front());
  EXPECT_TRUE(projection.point_camera().isApprox(Eigen::Vector3f(-0.5f, 1.0f, 4.0f), kTolerance));
  EXPECT_NEAR(projection.pixel().x(), 320.0f + 500.0f * (-0.5f / 4.0f), kTolerance);
  EXPECT_NEAR(projection.pixel().y(), 240.0f + 400.0f * (1.0f / 4.0f), kTolerance);
}

TEST(CameraPointProjector, PixelCoordinatesUseCornerOriginWithHalfPixelCenters) {
  constexpr float kTolerance = 1e-4f;
  domain::frame::PinholeCamera camera;
  camera.set_width(4);
  camera.set_height(2);
  camera.set_fx(2.0f);
  camera.set_fy(2.0f);
  camera.set_cx(2.0f);
  camera.set_cy(1.0f);
  const CameraPointProjection axis = CameraPointProjector::Run(Eigen::Vector3f(0, 0, 1), camera);
  EXPECT_NEAR(axis.pixel().x(), 2.0f, kTolerance);
  EXPECT_NEAR(axis.pixel().y(), 1.0f, kTolerance);
  const Eigen::Vector3f top_left_center((0.5f - camera.cx()) / camera.fx(),
                                        (0.5f - camera.cy()) / camera.fy(), 1.0f);
  const CameraPointProjection corner = CameraPointProjector::Run(top_left_center, camera);
  EXPECT_NEAR(corner.pixel().x(), 0.5f, kTolerance);
  EXPECT_NEAR(corner.pixel().y(), 0.5f, kTolerance);
}

TEST(CameraPointProjector, PointBehindCameraIsRejected) {
  const Eigen::Vector3f center(0.0f, 0.0f, 1.5f);
  const domain::frame::PinholeCamera camera = MakeCameraLookingAlongWorldX(center);
  const CameraPointProjection behind =
      CameraPointProjector::Run(center + Eigen::Vector3f(-1.0f, 0.1f, 0.1f), camera);
  EXPECT_FALSE(behind.is_in_front());
  EXPECT_LT(behind.point_camera().z(), 0.0f);
  EXPECT_EQ(behind.pixel(), Eigen::Vector2f::Zero());

  const CameraPointProjection on_plane =
      CameraPointProjector::Run(center + Eigen::Vector3f(0.0f, 1.0f, 0.0f), camera);
  EXPECT_FALSE(on_plane.is_in_front());
}

}  // namespace phase::core::geometry
