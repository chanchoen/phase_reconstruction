#include "infrastructure/sfm/vulkan/schur_complement_pass_with_vulkan.h"

#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "infrastructure/sfm/vulkan/bundle_adjustment_state.h"
#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"
#include "infrastructure/sfm/vulkan/sparse_least_squares_kernels.h"

namespace phase::infrastructure::sfm {

static void Linearize(const BundleAdjustmentState& state, SchurComplementPassWithVulkan* pass) {
  pass->SetTopology(state.topology());
  state.Upload(*pass);
  pass->Linearize(1.0f);
}

TEST(SchurComplementTopologyTest, CountsItsParts) {
  SchurComplementTopology topology;
  EXPECT_EQ(topology.PointCount(), 0u);
  topology.set_observation_cameras({0, 1, 0});
  topology.set_observation_points({0, 0, 1});
  topology.set_point_offsets({0, 2, 3});
  topology.set_camera_shared({0, 0});
  topology.set_shared_count(1);
  EXPECT_EQ(topology.ObservationCount(), 3u);
  EXPECT_EQ(topology.CameraCount(), 2u);
  EXPECT_EQ(topology.PointCount(), 2u);
  EXPECT_EQ(topology.shared_count(), 1u);
}

TEST(SchurComplementBlocksTest, KeepsTheFieldsItIsGiven) {
  SchurComplementBlocks blocks;
  blocks.set_gradient(Eigen::VectorXd::Ones(2));
  blocks.set_right_hand_side(Eigen::VectorXd::Constant(2, 2.0));
  blocks.set_diagonal(Eigen::VectorXd::Constant(2, 3.0));
  blocks.set_blocks({Eigen::MatrixXd::Identity(2, 2)});
  EXPECT_EQ(blocks.gradient()(1), 1.0);
  EXPECT_EQ(blocks.right_hand_side()(0), 2.0);
  EXPECT_EQ(blocks.diagonal()(1), 3.0);
  EXPECT_EQ(blocks.blocks().size(), 1u);
  SchurBackSubstitution substitution;
  substitution.set_predicted_decrease(4.0);
  substitution.point_steps().setZero(2, 3);
  EXPECT_EQ(substitution.predicted_decrease(), 4.0);
  EXPECT_EQ(substitution.point_steps().rows(), 2);
}

TEST(SchurComplementPassWithVulkanTest, AppliesASymmetricPositiveSchurComplement) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const BundleAdjustmentState state(
      test_support::PerturbedReconstruction(test_support::DistortedScene()), 1.0);
  SchurComplementPassWithVulkan pass(device, SparseLeastSquaresKernels::BundleAdjustment());
  Linearize(state, &pass);
  const float damping = 1e-4f;
  const SchurComplementBlocks blocks = pass.CalculateBlocks(damping);
  ASSERT_EQ(pass.ReducedSize(), 50u);
  ASSERT_EQ(blocks.blocks().size(), 9u);

  const Eigen::VectorXd first = Eigen::VectorXd::Random(50);
  const Eigen::VectorXd second = Eigen::VectorXd::Random(50);
  const Eigen::VectorXd first_product = pass.ApplySchurComplement(first, damping);
  const Eigen::VectorXd second_product = pass.ApplySchurComplement(second, damping);

  EXPECT_NEAR(second.dot(first_product), first.dot(second_product),
              1e-3 * std::abs(first.dot(second_product)));
  EXPECT_GT(first.dot(first_product), 0.0);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(SchurComplementPassWithVulkanTest, BlocksMatchTheDiagonalOfTheSchurComplement) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const BundleAdjustmentState state(
      test_support::PerturbedReconstruction(test_support::DistortedScene()), 1.0);
  SchurComplementPassWithVulkan pass(device, SparseLeastSquaresKernels::BundleAdjustment());
  Linearize(state, &pass);
  const float damping = 1e-4f;
  const SchurComplementBlocks blocks = pass.CalculateBlocks(damping);

  for (const Eigen::Index column : {Eigen::Index{2}, Eigen::Index{15}, Eigen::Index{49}}) {
    Eigen::VectorXd unit = Eigen::VectorXd::Zero(50);
    unit(column) = 1.0;
    const Eigen::VectorXd product = pass.ApplySchurComplement(unit, damping);
    const std::size_t block = column < 48 ? static_cast<std::size_t>(column / 6) : 8;
    const Eigen::Index local = column < 48 ? column % 6 : column - 48;
    EXPECT_NEAR(product(column), blocks.blocks()[block](local, local),
                2e-3 * std::abs(product(column)));
  }
}

TEST(SchurComplementPassWithVulkanTest, RejectsAnInconsistentTopology) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SchurComplementPassWithVulkan pass(device, SparseLeastSquaresKernels::BundleAdjustment());
  SchurComplementTopology topology;
  topology.set_observation_cameras({0, 3});
  topology.set_observation_points({0, 0});
  topology.set_point_offsets({0, 2});
  topology.set_camera_shared({0});
  topology.set_shared_count(1);
  EXPECT_THROW(pass.SetTopology(topology), std::invalid_argument);
  EXPECT_THROW(pass.UploadState(9, std::vector<float>{1.0f}), std::invalid_argument);
}

}  // namespace phase::infrastructure::sfm
