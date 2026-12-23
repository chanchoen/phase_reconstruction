#include "core/geometry/optimization/camera_pose_updater_with_adam.h"

#include <gtest/gtest.h>

#include <cmath>

#include "domain/frame/camera_pose_vector.h"
#include "domain/frame/pinhole_camera.h"
#include "test_support/cpu_reference/gaussian_parameter_updater_with_adam.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

static Eigen::Vector3f CameraCenter(const domain::frame::PinholeCamera& camera) {
  return -camera.rotation_camera_from_world().transpose() * camera.translation_camera_from_world();
}

TEST(CameraPoseUpdaterWithAdam, FirstStepTranslatesAlongCameraAxesByLearningRate) {
  constexpr float kRate = 1e-3f;
  const domain::frame::PinholeCamera original = test_support::MakeTiltedCamera(32, 24, 30.0f);
  domain::frame::PinholeCamera camera = original;
  CameraPoseAdamState state;
  domain::frame::CameraPoseVector gradient = domain::frame::CameraPoseVector::Zero();
  gradient << 0.3f, -2.0f, 0.0f, 0.0f, 0.0f, 0.0f;
  CameraPoseUpdaterWithAdam::Run(gradient, kRate, &state, &camera);

  EXPECT_EQ(state.step_count(), 1);
  EXPECT_TRUE(
      camera.rotation_camera_from_world().isApprox(original.rotation_camera_from_world(), 1e-6f));
  const Eigen::Vector3f expected_translation =
      original.translation_camera_from_world() + Eigen::Vector3f(-kRate, kRate, 0.0f);
  EXPECT_TRUE(camera.translation_camera_from_world().isApprox(expected_translation, 1e-6f));
}

TEST(CameraPoseUpdaterWithAdam, RotationStepTurnsAboutTheCameraCenter) {
  constexpr float kRate = 2e-3f;
  const domain::frame::PinholeCamera original = test_support::MakeTiltedCamera(32, 24, 30.0f);
  domain::frame::PinholeCamera camera = original;
  CameraPoseAdamState state;
  domain::frame::CameraPoseVector gradient = domain::frame::CameraPoseVector::Zero();
  gradient(5) = 0.7f;
  CameraPoseUpdaterWithAdam::Run(gradient, kRate, &state, &camera);

  const Eigen::Matrix3f expected_rotation =
      Eigen::AngleAxisf(-kRate, Eigen::Vector3f::UnitZ()).toRotationMatrix() *
      original.rotation_camera_from_world();
  EXPECT_TRUE(camera.rotation_camera_from_world().isApprox(expected_rotation, 1e-6f));
  EXPECT_TRUE(CameraCenter(camera).isApprox(CameraCenter(original), 1e-6f));
  EXPECT_NEAR(
      (camera.rotation_camera_from_world() * camera.rotation_camera_from_world().transpose() -
       Eigen::Matrix3f::Identity())
          .norm(),
      0.0f, 1e-6f);
}

TEST(CameraPoseUpdaterWithAdam, ZeroGradientLeavesPoseUnchangedAndIsDeterministic) {
  const domain::frame::PinholeCamera original = test_support::MakeTiltedCamera(32, 24, 30.0f);
  domain::frame::PinholeCamera camera = original;
  CameraPoseAdamState state;
  CameraPoseUpdaterWithAdam::Run(domain::frame::CameraPoseVector::Zero(), 1e-3f, &state, &camera);
  EXPECT_TRUE(camera.translation_camera_from_world().isApprox(
      original.translation_camera_from_world(), 1e-7f));
  EXPECT_TRUE(
      camera.rotation_camera_from_world().isApprox(original.rotation_camera_from_world(), 1e-6f));

  domain::frame::CameraPoseVector gradient;
  gradient << 0.1f, -0.2f, 0.3f, -0.4f, 0.5f, -0.6f;
  domain::frame::PinholeCamera first = original;
  domain::frame::PinholeCamera second = original;
  CameraPoseAdamState first_state;
  CameraPoseAdamState second_state;
  for (int step = 0; step < 5; ++step) {
    CameraPoseUpdaterWithAdam::Run(gradient, 1e-3f, &first_state, &first);
    CameraPoseUpdaterWithAdam::Run(gradient, 1e-3f, &second_state, &second);
  }
  EXPECT_TRUE(first.rotation_camera_from_world() == second.rotation_camera_from_world());
  EXPECT_TRUE(first.translation_camera_from_world() == second.translation_camera_from_world());
  EXPECT_EQ(first_state.step_count(), 5);
}

TEST(CameraPoseUpdaterWithAdam, RejectsInvalidInputs) {
  domain::frame::PinholeCamera camera = test_support::MakeCamera(8, 6, 10.0f);
  CameraPoseAdamState state;
  const domain::frame::CameraPoseVector gradient = domain::frame::CameraPoseVector::Ones();
  EXPECT_FALSE(CameraPoseUpdaterWithAdam::Run(gradient, 1e-3f, nullptr, &camera));
  EXPECT_FALSE(CameraPoseUpdaterWithAdam::Run(gradient, 1e-3f, &state, nullptr));
  EXPECT_FALSE(CameraPoseUpdaterWithAdam::Run(gradient, -1.0f, &state, &camera));
  domain::frame::CameraPoseVector non_finite = gradient;
  non_finite(2) = std::nanf("");
  EXPECT_FALSE(CameraPoseUpdaterWithAdam::Run(non_finite, 1e-3f, &state, &camera));
}

}  // namespace phase::core::geometry
