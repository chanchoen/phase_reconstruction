#include "infrastructure/vulkan/render_graph/vulkan_barrier_calculator.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::vulkan {

TEST(VulkanBarrierCalculatorTest, AFirstBufferWriteNeedsNoBarrier) {
  VulkanResourceState state;
  const VulkanBarrier barrier =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeWrite);
  EXPECT_FALSE(barrier.is_needed());
  EXPECT_TRUE(state.has_unsynchronized_write());
}

TEST(VulkanBarrierCalculatorTest, AReadAfterAWriteWaitsOnceForEachNewStage) {
  VulkanResourceState state;
  VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeWrite);
  const VulkanBarrier first =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeRead);
  ASSERT_TRUE(first.is_needed());
  EXPECT_EQ(first.src_stages(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
  EXPECT_EQ(first.src_access(), VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
  EXPECT_EQ(first.dst_access(), VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

  EXPECT_FALSE(
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeRead).is_needed());

  const VulkanBarrier transfer =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kTransferRead);
  ASSERT_TRUE(transfer.is_needed());
  EXPECT_EQ(transfer.src_stages(), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
  EXPECT_EQ(transfer.dst_stages(), VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT);
}

TEST(VulkanBarrierCalculatorTest, AWriteAfterReadsWaitsForEveryReader) {
  VulkanResourceState state;
  VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeWrite);
  VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeRead);
  VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kTransferRead);
  const VulkanBarrier barrier =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeWrite);
  ASSERT_TRUE(barrier.is_needed());
  EXPECT_EQ(barrier.src_stages(),
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT);
  EXPECT_EQ(barrier.src_access(), VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
}

TEST(VulkanBarrierCalculatorTest, ConsecutiveWritesAreOrdered) {
  VulkanResourceState state;
  VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kTransferWrite);
  const VulkanBarrier barrier =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeWrite);
  ASSERT_TRUE(barrier.is_needed());
  EXPECT_EQ(barrier.src_access(), VK_ACCESS_2_TRANSFER_WRITE_BIT);
}

TEST(VulkanBarrierCalculatorTest, ImagesChangeLayoutOnFirstUseAndBetweenUses) {
  VulkanResourceState state;
  state.set_is_image(true);
  const VulkanBarrier first =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeWrite);
  ASSERT_TRUE(first.is_needed());
  EXPECT_EQ(first.old_layout(), VK_IMAGE_LAYOUT_UNDEFINED);
  EXPECT_EQ(first.new_layout(), VK_IMAGE_LAYOUT_GENERAL);
  EXPECT_EQ(first.src_stages(), VK_PIPELINE_STAGE_2_NONE);

  const VulkanBarrier copy =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kTransferRead);
  ASSERT_TRUE(copy.is_needed());
  EXPECT_EQ(copy.old_layout(), VK_IMAGE_LAYOUT_GENERAL);
  EXPECT_EQ(copy.new_layout(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
  EXPECT_EQ(copy.src_access(), VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

  EXPECT_FALSE(
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kTransferRead).is_needed());

  const VulkanBarrier back =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeWrite);
  ASSERT_TRUE(back.is_needed());
  EXPECT_EQ(back.new_layout(), VK_IMAGE_LAYOUT_GENERAL);
  EXPECT_EQ(back.src_stages(), VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT);
}

TEST(VulkanBarrierCalculatorTest, AReaderInANewStageWaitsForTheLayoutChange) {
  VulkanResourceState state;
  state.set_is_image(true);
  VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kColorAttachmentWrite);
  const VulkanBarrier fragment =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kFragmentSampled);
  ASSERT_TRUE(fragment.is_needed());
  EXPECT_EQ(fragment.new_layout(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
  const VulkanBarrier compute =
      VulkanBarrierCalculator::Run(&state, VulkanResourceAccess::kComputeSampled);
  ASSERT_TRUE(compute.is_needed());
  EXPECT_EQ(compute.old_layout(), compute.new_layout());
  EXPECT_EQ(compute.src_stages(), VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
}

}  // namespace phase::infrastructure::vulkan
