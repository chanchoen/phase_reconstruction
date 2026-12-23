#include "domain/frame/pinhole_camera.h"

#include <gtest/gtest.h>

namespace phase::domain::frame {

static PinholeCamera MakeCamera() {
  PinholeCamera camera;
  camera.set_width(8);
  camera.set_height(6);
  camera.set_fx(10.0f);
  camera.set_fy(11.0f);
  camera.set_cx(4.0f);
  camera.set_cy(3.0f);
  return camera;
}

TEST(PinholeCameraTest, StartsEmptyAtTheWorldOriginAndIsNotValid) {
  const PinholeCamera camera;
  EXPECT_EQ(camera.width(), 0);
  EXPECT_EQ(camera.height(), 0);
  EXPECT_FLOAT_EQ(camera.fx(), 0.0f);
  EXPECT_FLOAT_EQ(camera.fy(), 0.0f);
  EXPECT_FLOAT_EQ(camera.cx(), 0.0f);
  EXPECT_FLOAT_EQ(camera.cy(), 0.0f);
  EXPECT_TRUE(camera.rotation_camera_from_world().isIdentity());
  EXPECT_TRUE(camera.translation_camera_from_world().isZero());
  EXPECT_FALSE(camera.IsValid());
}

TEST(PinholeCameraTest, KeepsTheFieldsItIsGiven) {
  const PinholeCamera camera = MakeCamera();
  EXPECT_EQ(camera.width(), 8);
  EXPECT_EQ(camera.height(), 6);
  EXPECT_FLOAT_EQ(camera.fx(), 10.0f);
  EXPECT_FLOAT_EQ(camera.fy(), 11.0f);
  EXPECT_FLOAT_EQ(camera.cx(), 4.0f);
  EXPECT_FLOAT_EQ(camera.cy(), 3.0f);
  EXPECT_TRUE(camera.IsValid());
}

TEST(PinholeCameraTest, EqualsOnlyACameraWithTheSameIntrinsicsAndPose) {
  EXPECT_EQ(MakeCamera(), MakeCamera());
  PinholeCamera other_focal = MakeCamera();
  other_focal.set_fx(12.0f);
  EXPECT_FALSE(other_focal == MakeCamera());
  PinholeCamera moved = MakeCamera();
  moved.translation_camera_from_world().x() = 1.0f;
  EXPECT_FALSE(moved == MakeCamera());
}

TEST(PinholeCameraTest, CenterInWorldIsTheWorldPointThatMapsToTheCameraOrigin) {
  PinholeCamera camera;
  camera.rotation_camera_from_world() =
      Eigen::AngleAxisf(0.5f, Eigen::Vector3f(1.0f, 2.0f, 3.0f).normalized()).toRotationMatrix();
  camera.translation_camera_from_world() = Eigen::Vector3f(0.5f, -1.0f, 2.0f);
  const Eigen::Vector3f center = camera.CenterInWorld();
  const Eigen::Vector3f in_camera =
      camera.rotation_camera_from_world() * center + camera.translation_camera_from_world();
  EXPECT_TRUE(in_camera.isZero(1e-5f));
}

TEST(PinholeCameraTest, AnUnmovedCameraSitsAtTheWorldOrigin) {
  EXPECT_EQ(PinholeCamera().CenterInWorld(), Eigen::Vector3f::Zero());
}

}  // namespace phase::domain::frame
