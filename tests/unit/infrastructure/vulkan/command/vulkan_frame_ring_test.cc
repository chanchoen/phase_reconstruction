#include "infrastructure/vulkan/command/vulkan_frame_ring.h"

#include <gtest/gtest.h>

#include <stdexcept>

#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanFrameRingTest, NumbersSubmissionsAndWaitsForTheSlotItReuses) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanFrameRing ring(device->queue(), 2);
  EXPECT_EQ(ring.recording_value(), 1u);
  ring.Begin();
  EXPECT_EQ(ring.Submit(), 1u);
  ring.Begin();
  EXPECT_EQ(ring.Submit(), 2u);
  ring.Begin();
  EXPECT_GE(ring.CompletedValue(), 1u);
  EXPECT_EQ(ring.SubmitAndWait(), 3u);
  EXPECT_GE(ring.CompletedValue(), 3u);
  EXPECT_THROW(ring.Submit(), std::logic_error);
  EXPECT_GE(device->queue().LastSubmittedValue(), 3u);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan
