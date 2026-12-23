#include "infrastructure/sfm/vulkan/bundle_adjustment_state.h"

#include <gtest/gtest.h>

#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"

namespace phase::infrastructure::sfm {

static domain::sfm::SfmReconstruction Truth() {
  return phase::test_support::MakeSyntheticReconstruction(test_support::DistortedScene());
}

TEST(BundleAdjustmentStateTest, DescribesEveryRegisteredObservation) {
  const BundleAdjustmentState state(Truth(), 1.0);
  EXPECT_EQ(state.topology().CameraCount(), 8u);
  EXPECT_EQ(state.topology().PointCount(), 60u);
  EXPECT_EQ(state.topology().ObservationCount(), 480u);
  EXPECT_EQ(state.topology().shared_count(), 1u);
}

TEST(BundleAdjustmentStateTest, HasNoCostAtTheTrueScene) {
  const BundleAdjustmentState state(Truth(), 1.0);
  EXPECT_LT(state.Cost(), 1e-6);
}

TEST(BundleAdjustmentStateTest, WritesBackTheSceneItRead) {
  const domain::sfm::SfmReconstruction truth = Truth();
  const BundleAdjustmentState state(truth, 1.0);
  domain::sfm::SfmReconstruction written = truth;
  written.point_positions().setZero();
  written.translations_camera_from_world().setZero();
  state.Write(&written);
  EXPECT_LT((written.point_positions() - truth.point_positions()).cwiseAbs().maxCoeff(), 1e-12);
  EXPECT_LT((written.translations_camera_from_world() - truth.translations_camera_from_world())
                .cwiseAbs()
                .maxCoeff(),
            1e-12);
  EXPECT_EQ(written.cameras()[0].params(), truth.cameras()[0].params());
}

TEST(BundleAdjustmentStateTest, MovesAndRevertsItsValues) {
  BundleAdjustmentState state(Truth(), 1.0);
  Eigen::VectorXd step = Eigen::VectorXd::Zero(8 * 6 + 2);
  step(3) = 0.01;
  step(48) = 5.0;
  Eigen::Matrix<double, Eigen::Dynamic, 3> point_steps =
      Eigen::Matrix<double, Eigen::Dynamic, 3>::Zero(60, 3);
  point_steps(4, 1) = 0.02;

  state.Move(step, point_steps, 0.0);
  EXPECT_GT(state.Cost(), 1.0);
  domain::sfm::SfmReconstruction moved = Truth();
  state.Write(&moved);
  EXPECT_NEAR(moved.cameras()[0].params()[0], 505.0, 1e-9);

  state.Revert();
  EXPECT_LT(state.Cost(), 1e-6);
}

TEST(BundleAdjustmentStateTest, RejectsAnUnsupportedCameraModel) {
  domain::sfm::SfmReconstruction reconstruction = Truth();
  reconstruction.cameras()[0].set_model(domain::frame::SparseCameraModel::kOpencvFisheye);
  EXPECT_THROW(BundleAdjustmentState(reconstruction, 1.0), std::invalid_argument);
}

}  // namespace phase::infrastructure::sfm
