#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

TEST(SplatPreparationResourcesWithVulkanTest, SlotsKeepTheirBufferUntilReleased) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatPreparationResourcesWithVulkan resources(*device);
  using Resources = SplatPreparationResourcesWithVulkan;
  const vulkan::VulkanBuffer& keys = resources.Buffer(Resources::kKeys0, 4096);
  EXPECT_GE(keys.byte_count(), 4096u);
  EXPECT_EQ(&resources.Buffer(Resources::kKeys0, 16), &keys);
  EXPECT_EQ(resources.largest_buffer_bytes(Resources::kKeys0), keys.byte_count());
  resources.Release(Resources::kKeys0);
  EXPECT_EQ(resources.largest_buffer_bytes(Resources::kKeys0), 0u);
  resources.Buffer(Resources::kValues0, 64);
  resources.ReleaseAll();
  EXPECT_EQ(resources.largest_buffer_bytes(Resources::kValues0), 0u);
  device->CollectRetired();
}

TEST(SplatPreparationResourcesWithVulkanTest, TrackedSubmissionIsWaitedOnce) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatPreparationResourcesWithVulkan resources(*device);
  EXPECT_FALSE(resources.has_submission());
  vulkan::VulkanBuffer& words =
      resources.Buffer(SplatPreparationResourcesWithVulkan::kTileCounts, 4 * sizeof(std::uint32_t));
  vulkan::VulkanComputeRecording recording(*device, resources.frames(), resources.uploads());
  recording.Fill(words, 7u, 4 * sizeof(std::uint32_t));
  resources.TrackSubmission(recording.Submit(), std::chrono::steady_clock::now());
  EXPECT_TRUE(resources.has_submission());
  resources.WaitForSubmission();
  EXPECT_FALSE(resources.has_submission());
  EXPECT_GE(resources.ReclaimSubmission(), 0.0);
  EXPECT_EQ(test_support::ReadPreparationValues<std::uint32_t>(*device, resources, words, 4),
            std::vector<std::uint32_t>(4, 7u));
}

}  // namespace phase::infrastructure::splat
