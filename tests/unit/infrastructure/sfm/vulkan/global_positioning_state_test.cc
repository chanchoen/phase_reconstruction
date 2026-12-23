#include "infrastructure/sfm/vulkan/global_positioning_state.h"

#include <gtest/gtest.h>

#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"

namespace phase::infrastructure::sfm {

static domain::sfm::SfmReconstruction Truth() {
  return phase::test_support::MakeSyntheticReconstruction(
      phase::test_support::MakeSyntheticSfmScene({}));
}

TEST(GlobalPositioningStateTest, UsesOneSharedBlockForEveryCamera) {
  const GlobalPositioningState state(Truth(), 0.1);
  EXPECT_EQ(state.topology().CameraCount(), 8u);
  EXPECT_EQ(state.topology().shared_count(), 1u);
  EXPECT_EQ(state.topology().ObservationCount(), 480u);
}

TEST(GlobalPositioningStateTest, CostsTheDistanceBetweenDirectionAndScaledOffset) {
  GlobalPositioningState state(Truth(), 0.1);
  const double cost = state.Cost();
  EXPECT_GT(cost, 1.0);
  state.Move(Eigen::VectorXd::Zero(25), Eigen::Matrix<double, Eigen::Dynamic, 3>::Zero(60, 3), 0.0);
  EXPECT_LT(state.Cost(), 1e-10 * cost);
  state.Revert();
  EXPECT_EQ(state.Cost(), cost);
}

TEST(GlobalPositioningStateTest, WritesCentersAsTranslations) {
  const domain::sfm::SfmReconstruction truth = Truth();
  const GlobalPositioningState state(truth, 0.1);
  domain::sfm::SfmReconstruction written = truth;
  written.translations_camera_from_world().setZero();
  written.point_positions().setZero();
  state.Write(&written);
  EXPECT_LT((written.translations_camera_from_world() - truth.translations_camera_from_world())
                .cwiseAbs()
                .maxCoeff(),
            1e-12);
  EXPECT_EQ(written.point_positions(), truth.point_positions());
}

TEST(GlobalPositioningStateTest, DropsTracksShorterThanThreeImages) {
  domain::sfm::SfmReconstruction reconstruction = Truth();
  for (std::size_t image = 2; image < 8; ++image) {
    reconstruction.is_registered()[image] = 0;
  }
  const GlobalPositioningState state(reconstruction, 0.1);
  EXPECT_EQ(state.topology().PointCount(), 0u);
}

}  // namespace phase::infrastructure::sfm
