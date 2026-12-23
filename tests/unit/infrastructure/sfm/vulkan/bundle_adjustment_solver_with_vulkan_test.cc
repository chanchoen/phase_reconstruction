#include "infrastructure/sfm/vulkan/bundle_adjustment_solver_with_vulkan.h"

#include <gtest/gtest.h>

#include <memory>
#include <stop_token>
#include <vector>

#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"
#include "test_support/cpu_reference/bundle_adjustment_solver_with_cpu_reference.h"

namespace phase::infrastructure::sfm {

TEST(BundleAdjustmentSolverWithVulkanTest, RemovesTheReprojectionErrorOfAPerturbedScene) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const phase::test_support::SyntheticSfmScene scene = test_support::DistortedScene();
  BundleAdjustmentSolverWithVulkan solver(std::make_shared<StructureFromMotionDevice>(device));

  const domain::sfm::OptimizedReconstruction optimized =
      solver.Run(test_support::PerturbedReconstruction(scene), {});

  EXPECT_GT(optimized.initial_cost(), 1.0);
  EXPECT_LT(optimized.final_cost(), 1e-4);
  EXPECT_NEAR(optimized.reconstruction().cameras()[0].params()[0], 500.0, 0.05);
  EXPECT_NEAR(optimized.reconstruction().cameras()[0].params()[3], 0.05, 1e-4);
  EXPECT_FALSE(optimized.is_stopped());
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(BundleAdjustmentSolverWithVulkanTest, RecoversTheOpencvModelOfAPerturbedScene) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  phase::test_support::SyntheticSfmSceneOptions options;
  options.uses_opencv_model = true;
  options.radial_distortion = 0.08;
  options.second_radial_distortion = 0.3;
  options.first_tangential_distortion = 0.004;
  options.second_tangential_distortion = -0.006;
  const phase::test_support::SyntheticSfmScene scene =
      phase::test_support::MakeSyntheticSfmScene(options);
  domain::sfm::SfmReconstruction start = test_support::PerturbedReconstruction(scene);
  start.cameras()[0].set_params({540.0, 470.0, 320.0, 240.0, 0.0, 0.0, 0.0, 0.0});
  BundleAdjustmentSolverWithVulkan solver(std::make_shared<StructureFromMotionDevice>(device));

  const domain::sfm::OptimizedReconstruction optimized = solver.Run(start, {});

  const std::vector<double>& params = optimized.reconstruction().cameras()[0].params();
  EXPECT_GT(optimized.initial_cost(), 1.0);
  EXPECT_LT(optimized.final_cost(), 1e-3);
  EXPECT_NEAR(params[0], 500.0, 0.5);
  EXPECT_NEAR(params[1], 500.0, 0.5);
  EXPECT_EQ(params[2], 320.0);
  EXPECT_EQ(params[3], 240.0);
  EXPECT_NEAR(params[4], 0.08, 0.02);
  EXPECT_NEAR(params[6], 0.004, 1e-3);
  EXPECT_NEAR(params[7], -0.006, 1e-3);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(BundleAdjustmentSolverWithVulkanTest, AgreesWithTheCpuReference) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const phase::test_support::SyntheticSfmScene scene = test_support::DistortedScene();
  const domain::sfm::SfmReconstruction start = test_support::PerturbedReconstruction(scene);
  BundleAdjustmentSolverWithVulkan solver(std::make_shared<StructureFromMotionDevice>(device));
  BundleAdjustmentSolverWithCpuReference reference;

  const domain::sfm::OptimizedReconstruction optimized = solver.Run(start, {});
  const domain::sfm::OptimizedReconstruction expected = reference.Run(start, {});

  EXPECT_NEAR(optimized.initial_cost(), expected.initial_cost(), 1e-6 * expected.initial_cost());
  EXPECT_NEAR(optimized.reconstruction().cameras()[0].params()[0],
              expected.reconstruction().cameras()[0].params()[0], 0.05);
  EXPECT_LT(test_support::LargestShapeError(optimized.reconstruction(), expected.reconstruction()),
            1e-4);
}

TEST(BundleAdjustmentSolverWithVulkanTest, LeavesAReconstructionWithoutObservationsUnchanged) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  domain::sfm::SfmReconstruction start =
      test_support::PerturbedReconstruction(test_support::DistortedScene());
  start.is_registered().assign(start.ImageCount(), 0);
  BundleAdjustmentSolverWithVulkan solver(std::make_shared<StructureFromMotionDevice>(device));

  const domain::sfm::OptimizedReconstruction optimized = solver.Run(start, {});

  EXPECT_EQ(optimized.iteration_count(), 0u);
  EXPECT_EQ(optimized.reconstruction().point_positions(), start.point_positions());
}

TEST(BundleAdjustmentSolverWithVulkanTest, StopsWhenAsked) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  std::stop_source stop;
  stop.request_stop();
  BundleAdjustmentSolverWithVulkan solver(std::make_shared<StructureFromMotionDevice>(device));

  const domain::sfm::OptimizedReconstruction optimized = solver.Run(
      test_support::PerturbedReconstruction(test_support::DistortedScene()), stop.get_token());

  EXPECT_TRUE(optimized.is_stopped());
  EXPECT_EQ(optimized.iteration_count(), 0u);
}

}  // namespace phase::infrastructure::sfm
