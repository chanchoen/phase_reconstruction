#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_kernels.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

static VulkanComputeKernelDescription ScanBlocksDescription() {
  VulkanComputeKernelDescription description;
  description.set_name("scan_blocks");
  description.set_spirv(splat::SplatPreparationKernels::ScanBlocks());
  description.set_buffer_bindings({0, 2, 3});
  description.set_push_constant_bytes(sizeof(splat::VulkanScanParameters));
  return description;
}

TEST(VulkanComputeKernel, BindsOneStorageBufferPerDescribedBinding) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanComputeKernel kernel(*device, ScanBlocksDescription());
  EXPECT_EQ(kernel.name(), "scan_blocks");
  ASSERT_EQ(kernel.storage_buffer_count(), 3u);
  EXPECT_EQ(kernel.buffer_binding(0), 0u);
  EXPECT_EQ(kernel.buffer_binding(1), 2u);
  EXPECT_EQ(kernel.buffer_binding(2), 3u);
  EXPECT_THROW(kernel.buffer_binding(3), std::out_of_range);

  const VulkanPipelineLayoutDescription& layout = kernel.layout().description();
  EXPECT_EQ(layout.bindings(), std::vector<VkDescriptorType>(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER));
  EXPECT_EQ(layout.binding_numbers(), std::vector<std::uint32_t>({0, 2, 3}));
  EXPECT_EQ(layout.stages(), static_cast<VkShaderStageFlags>(VK_SHADER_STAGE_COMPUTE_BIT));
  EXPECT_EQ(layout.push_constant_bytes(), sizeof(splat::VulkanScanParameters));
  EXPECT_NE(kernel.layout().layout(), VK_NULL_HANDLE);
  EXPECT_NE(kernel.pipeline().pipeline(), VK_NULL_HANDLE);
  EXPECT_EQ(&kernel.pipeline().layout(), &kernel.layout());
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanComputeKernel, RejectsPushConstantsThatAreNotWholeWords) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanComputeKernelDescription description = ScanBlocksDescription();
  description.set_push_constant_bytes(6);
  EXPECT_THROW(VulkanComputeKernel(*device, description), std::invalid_argument);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan
