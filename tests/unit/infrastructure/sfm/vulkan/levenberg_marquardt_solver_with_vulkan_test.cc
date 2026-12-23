#include "infrastructure/sfm/vulkan/levenberg_marquardt_solver_with_vulkan.h"

#include <gtest/gtest.h>

#include <memory>
#include <stop_token>

#include "infrastructure/sfm/vulkan/bundle_adjustment_state.h"
#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"
#include "infrastructure/sfm/vulkan/sparse_least_squares_kernels.h"

namespace phase::infrastructure::sfm {

TEST(LevenbergMarquardtOptionsTest, KeepsTheFieldsItIsGiven) {
  LevenbergMarquardtOptions options;
  EXPECT_EQ(options.max_iteration_count(), 0u);
  options.set_initial_radius(10.0);
  options.set_max_radius(100.0);
  options.set_max_iteration_count(3);
  options.set_huber_scale(0.5);
  EXPECT_EQ(options.initial_radius(), 10.0);
  EXPECT_EQ(options.max_radius(), 100.0);
  EXPECT_EQ(options.max_iteration_count(), 3u);
  EXPECT_EQ(options.huber_scale(), 0.5);
}

TEST(LevenbergMarquardtSolverWithVulkanTest, LowersTheCostWithinTheIterationLimit) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::sfm::SfmReconstruction reconstruction =
      test_support::PerturbedReconstruction(test_support::DistortedScene());
  BundleAdjustmentState state(reconstruction, 1.0);
  StructureFromMotionDevice structure_from_motion_device(device);
  LevenbergMarquardtOptions options;
  options.set_max_iteration_count(2);

  const domain::sfm::OptimizedReconstruction optimized = LevenbergMarquardtSolverWithVulkan::Run(
      structure_from_motion_device, SparseLeastSquaresKernels::BundleAdjustment(), state,
      reconstruction, options, {});

  EXPECT_EQ(optimized.iteration_count(), 2u);
  EXPECT_LT(optimized.final_cost(), 0.5 * optimized.initial_cost());
  EXPECT_GT(optimized.linear_iteration_count(), 0u);
  EXPECT_FALSE(optimized.is_stopped());
  EXPECT_NEAR(state.Cost(), optimized.final_cost(), 1e-9 * optimized.final_cost());
}

TEST(LevenbergMarquardtSolverWithVulkanTest, ReturnsTheReconstructionWithoutObservations) {
  domain::sfm::SfmReconstruction reconstruction =
      test_support::PerturbedReconstruction(test_support::DistortedScene());
  for (std::size_t image = 1; image < reconstruction.ImageCount(); ++image) {
    reconstruction.is_registered()[image] = 0;
  }
  BundleAdjustmentState state(reconstruction, 1.0);
  StructureFromMotionDevice structure_from_motion_device(nullptr);
  LevenbergMarquardtOptions options;
  options.set_max_iteration_count(2);

  const domain::sfm::OptimizedReconstruction optimized = LevenbergMarquardtSolverWithVulkan::Run(
      structure_from_motion_device, SparseLeastSquaresKernels::BundleAdjustment(), state,
      reconstruction, options, {});

  EXPECT_EQ(optimized.iteration_count(), 0u);
  EXPECT_EQ(optimized.reconstruction().point_positions(), reconstruction.point_positions());
}

}  // namespace phase::infrastructure::sfm
