#include "infrastructure/vulkan/pipeline/vulkan_pipeline_cache.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_kernels.h"
#include "infrastructure/vulkan/pipeline/vulkan_compute_pipeline.h"
#include "infrastructure/vulkan/pipeline/vulkan_pipeline_layout.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

static std::uint32_t HeaderWord(const std::vector<std::uint8_t>& data, std::size_t offset) {
  std::uint32_t word = 0;
  std::memcpy(&word, data.data() + offset, sizeof(word));
  return word;
}

static void BuildScanPipeline(const VulkanDeviceHandles& handles, VkPipelineCache cache) {
  const VulkanPipelineLayout layout(
      handles, {std::vector<VkDescriptorType>(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
                VK_SHADER_STAGE_COMPUTE_BIT,
                sizeof(splat::VulkanScanParameters),
                {0, 2, 3}});
  const VulkanComputePipeline pipeline(layout, splat::SplatPreparationKernels::ScanBlocks(), {},
                                       cache);
  EXPECT_NE(pipeline.pipeline(), VK_NULL_HANDLE);
}

TEST(VulkanPipelineCache, ExportsItsPipelinesBehindTheStandardHeader) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanPipelineCache cache(device->handles());
  ASSERT_NE(cache.cache(), VK_NULL_HANDLE);
  const std::size_t empty_size = cache.Data().size();
  BuildScanPipeline(device->handles(), cache.cache());
  const std::vector<std::uint8_t> data = cache.Data();
  ASSERT_GE(data.size(), 32u);
  EXPECT_GE(data.size(), empty_size);
  EXPECT_GE(HeaderWord(data, 0), 32u);
  EXPECT_EQ(HeaderWord(data, 4), static_cast<std::uint32_t>(VK_PIPELINE_CACHE_HEADER_VERSION_ONE));
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanPipelineCache, SeedsFromSavedDataAndIgnoresAStaleCache) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  std::vector<std::uint8_t> saved;
  {
    const VulkanPipelineCache source(device->handles());
    BuildScanPipeline(device->handles(), source.cache());
    saved = source.Data();
  }
  ASSERT_GE(saved.size(), 32u);
  const VulkanPipelineCache seeded(device->handles(), saved);
  EXPECT_NE(seeded.cache(), VK_NULL_HANDLE);
  EXPECT_FALSE(seeded.Data().empty());

  std::vector<std::uint8_t> stale = saved;
  for (std::size_t byte = 16; byte < 32; ++byte) {
    stale[byte] = static_cast<std::uint8_t>(stale[byte] ^ 0xffu);
  }
  const VulkanPipelineCache from_stale(device->handles(), stale);
  EXPECT_NE(from_stale.cache(), VK_NULL_HANDLE);
  BuildScanPipeline(device->handles(), from_stale.cache());
  EXPECT_FALSE(from_stale.Data().empty());
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan
