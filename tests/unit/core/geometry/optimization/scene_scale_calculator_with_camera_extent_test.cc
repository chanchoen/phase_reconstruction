#include "core/geometry/optimization/scene_scale_calculator_with_camera_extent.h"

#include <gtest/gtest.h>

#include <vector>

namespace phase::core::geometry {

static domain::frame::PinholeCamera MakeCameraAt(const Eigen::Vector3f& center,
                                                 const Eigen::Matrix3f& rotation) {
  domain::frame::PinholeCamera camera;
  camera.set_width(4);
  camera.set_height(4);
  camera.set_fx(1.0f);
  camera.set_fy(1.0f);
  camera.rotation_camera_from_world() = rotation;
  camera.translation_camera_from_world() = -(rotation * center);
  return camera;
}

TEST(SceneScaleCalculatorWithCameraExtent, IsTheLargestCenterDistanceFromTheMeanTimesMargin) {
  const Eigen::Matrix3f rotation =
      Eigen::AngleAxisf(0.7f, Eigen::Vector3f(1.0f, 2.0f, 3.0f).normalized()).toRotationMatrix();
  const std::vector<domain::frame::PinholeCamera> cameras = {
      MakeCameraAt(Eigen::Vector3f(1.0f, 0.0f, 0.0f), rotation),
      MakeCameraAt(Eigen::Vector3f(-1.0f, 0.0f, 0.0f), Eigen::Matrix3f::Identity()),
      MakeCameraAt(Eigen::Vector3f(0.0f, 4.0f, 0.0f), rotation),
      MakeCameraAt(Eigen::Vector3f(0.0f, 0.0f, 0.0f), Eigen::Matrix3f::Identity())};
  EXPECT_NEAR(SceneScaleCalculatorWithCameraExtent::Run(cameras), 3.0f * 1.1f, 1e-5f);
}

TEST(SceneScaleCalculatorWithCameraExtent, CoincidentOrMissingCamerasGiveOne) {
  EXPECT_EQ(SceneScaleCalculatorWithCameraExtent::Run({}), 1.0f);
  const std::vector<domain::frame::PinholeCamera> cameras = {
      MakeCameraAt(Eigen::Vector3f(2.0f, 3.0f, 4.0f), Eigen::Matrix3f::Identity()),
      MakeCameraAt(Eigen::Vector3f(2.0f, 3.0f, 4.0f), Eigen::Matrix3f::Identity())};
  EXPECT_EQ(SceneScaleCalculatorWithCameraExtent::Run(cameras), 1.0f);
}

}  // namespace phase::core::geometry
