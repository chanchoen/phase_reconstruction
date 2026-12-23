#include "infrastructure/sfm/vulkan/global_positioning_solver_with_vulkan.h"

#include <gtest/gtest.h>

#include <memory>
#include <stop_token>

#include "infrastructure/sfm/vulkan/sfm_vulkan_test_support.h"

namespace phase::infrastructure::sfm {

TEST(GlobalPositioningSolverWithVulkanTest, PlacesCamerasAndPointsFromARandomStart) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const phase::test_support::SyntheticSfmScene scene =
      phase::test_support::MakeSyntheticSfmScene({});
  const domain::sfm::SfmReconstruction truth =
      phase::test_support::MakeSyntheticReconstruction(scene);
  GlobalPositioningSolverWithVulkan solver(std::make_shared<StructureFromMotionDevice>(device));

  const domain::sfm::OptimizedReconstruction optimized =
      solver.Run(test_support::RandomStartReconstruction(scene), {});

  EXPECT_LT(optimized.final_cost(), 1e-6 * optimized.initial_cost());
  EXPECT_LT(test_support::LargestShapeError(optimized.reconstruction(), truth), 1e-3);
  EXPECT_GT(optimized.iteration_count(), 0u);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(GlobalPositioningSolverWithVulkanTest, KeepsTheRotationsItIsGiven) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const phase::test_support::SyntheticSfmScene scene =
      phase::test_support::MakeSyntheticSfmScene({});
  const domain::sfm::SfmReconstruction start = test_support::RandomStartReconstruction(scene);
  GlobalPositioningSolverWithVulkan solver(std::make_shared<StructureFromMotionDevice>(device));

  const domain::sfm::OptimizedReconstruction optimized = solver.Run(start, {});

  EXPECT_EQ(optimized.reconstruction().rotations_camera_from_world()[3],
            start.rotations_camera_from_world()[3]);
}

TEST(GlobalPositioningSolverWithVulkanTest, StopsWhenAsked) {
  const std::shared_ptr<vulkan::VulkanDevice> device = test_support::SharedSfmVulkanDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  std::stop_source stop;
  stop.request_stop();
  GlobalPositioningSolverWithVulkan solver(std::make_shared<StructureFromMotionDevice>(device));

  const domain::sfm::OptimizedReconstruction optimized = solver.Run(
      test_support::RandomStartReconstruction(phase::test_support::MakeSyntheticSfmScene({})),
      stop.get_token());

  EXPECT_TRUE(optimized.is_stopped());
}

}  // namespace phase::infrastructure::sfm
