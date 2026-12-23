#include "infrastructure/vulkan/command/vulkan_queue.h"

#include <gtest/gtest.h>

#include <cstdint>

#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanQueue, NumbersSubmissionsOnItsOwnTimeline) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanQueue queue(device->handles(), VulkanQueueRole::kInteractive);
  EXPECT_EQ(queue.queue(), device->handles().queue());
  EXPECT_EQ(&queue.handles(), &device->handles());
  EXPECT_NE(queue.timeline(), VK_NULL_HANDLE);
  EXPECT_EQ(queue.LastSubmittedValue(), 0u);
  EXPECT_EQ(queue.CompletedValue(), 0u);
  EXPECT_TRUE(queue.IsComplete(0));
  queue.Wait(0);

  EXPECT_EQ(queue.Submit({}), 1u);
  EXPECT_EQ(queue.Submit({}), 2u);
  EXPECT_EQ(queue.LastSubmittedValue(), 2u);
  queue.Wait(2);
  EXPECT_EQ(queue.CompletedValue(), 2u);
  EXPECT_TRUE(queue.IsComplete(1));
  EXPECT_FALSE(queue.IsComplete(3));
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanQueue, WaitsOnAndSignalsTheCallersSemaphores) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanQueue queue(device->handles(), VulkanQueueRole::kInteractive);
  VulkanQueue signalled(device->handles(), VulkanQueueRole::kInteractive);
  const std::uint64_t first = queue.Submit({});
  const std::uint64_t second =
      queue.Submit({}, {{queue.timeline(), first}}, {{signalled.timeline(), 5}});
  EXPECT_EQ(second, first + 1);
  queue.WaitIdle();
  EXPECT_TRUE(queue.IsComplete(second));
  EXPECT_EQ(signalled.CompletedValue(), 5u);
  EXPECT_EQ(signalled.LastSubmittedValue(), 0u);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanQueue, CarriesTheCommandBuffersOfAFrameRing) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanQueue queue(device->handles(), VulkanQueueRole::kBackground);
  EXPECT_EQ(queue.queue(), device->handles().QueueFor(VulkanQueueRole::kBackground));
  {
    VulkanFrameRing frames(queue, 1);
    frames.Begin();
    frames.SubmitAndWait();
  }
  EXPECT_EQ(queue.LastSubmittedValue(), 1u);
  queue.WaitIdle();
  EXPECT_TRUE(queue.IsComplete(1));
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan
