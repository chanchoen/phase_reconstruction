#include "core/module/reconstruction/training/gaussian_training_parameters.h"

#include <gtest/gtest.h>

#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "test_support/rasterization_test_support.h"

namespace phase::core::module {

TEST(GaussianTrainingParametersTest, StartsEmpty) {
  const GaussianTrainingParameters parameters;
  EXPECT_EQ(parameters.gaussians().size(), 0);
  EXPECT_TRUE(parameters.cameras().empty());
  EXPECT_TRUE(parameters.pose_states().empty());
  EXPECT_EQ(parameters.optimizer_state().first_moments().positions().size(), 0);
}

TEST(GaussianTrainingParametersTest, KeepsTheFieldsItIsGiven) {
  domain::splat::GaussianSet gaussians = geometry::test_support::MakeEmptySet(0);
  geometry::test_support::AppendGaussian(&gaussians, Eigen::Vector3f::Constant(1.0f), 0.1f, 0.5f,
                                         Eigen::Vector3f::Constant(0.5f));
  const std::vector<domain::frame::PinholeCamera> cameras = {
      geometry::test_support::MakeCamera(8, 6, 10.0f)};
  geometry::CameraPoseAdamState pose_state;
  pose_state.set_step_count(4);
  domain::splat::AdamOptimizerState optimizer_state;
  optimizer_state.first_moments().positions() = Eigen::MatrixXf::Ones(1, 3);
  GaussianTrainingParameters parameters;
  parameters.set_gaussians(gaussians);
  parameters.set_cameras(cameras);
  parameters.set_pose_states({pose_state});
  parameters.set_optimizer_state(optimizer_state);
  EXPECT_EQ(parameters.gaussians().positions(), gaussians.positions());
  EXPECT_EQ(parameters.cameras(), cameras);
  ASSERT_EQ(parameters.pose_states().size(), 1u);
  EXPECT_EQ(parameters.pose_states()[0].step_count(), 4);
  EXPECT_EQ(parameters.optimizer_state().first_moments().positions(), Eigen::MatrixXf::Ones(1, 3));
}

TEST(GaussianTrainingParametersTest, EditsItsValuesInPlace) {
  GaussianTrainingParameters parameters;
  parameters.cameras().push_back(geometry::test_support::MakeCamera(8, 6, 10.0f));
  parameters.pose_states().resize(2);
  parameters.gaussians().set_sh_degree(1);
  parameters.optimizer_state().first_moments().positions() = Eigen::MatrixXf::Zero(2, 3);
  EXPECT_EQ(parameters.cameras().size(), 1u);
  EXPECT_EQ(parameters.pose_states().size(), 2u);
  EXPECT_EQ(parameters.gaussians().sh_degree(), 1);
  EXPECT_EQ(parameters.optimizer_state().first_moments().positions().rows(), 2);
}

}  // namespace phase::core::module
