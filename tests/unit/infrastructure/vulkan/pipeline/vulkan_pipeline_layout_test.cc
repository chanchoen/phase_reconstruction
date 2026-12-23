#include "infrastructure/vulkan/pipeline/vulkan_pipeline_layout.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

static VulkanPipelineLayoutDescription StorageBufferDescription(
    std::uint32_t push_constant_bytes, std::vector<std::uint32_t> binding_numbers) {
  VulkanPipelineLayoutDescription description;
  description.set_bindings(std::vector<VkDescriptorType>(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER));
  description.set_stages(VK_SHADER_STAGE_COMPUTE_BIT);
  description.set_push_constant_bytes(push_constant_bytes);
  description.set_binding_numbers(std::move(binding_numbers));
  return description;
}

TEST(VulkanPipelineLayout, NumbersBindingsByPositionUnlessTold) {
  const VulkanPipelineLayoutDescription dense = StorageBufferDescription(0, {});
  EXPECT_EQ(dense.BindingNumber(2), 2u);
  EXPECT_EQ(dense.IndexOfBinding(1), 1u);
  EXPECT_THROW(dense.IndexOfBinding(3), std::out_of_range);

  const VulkanPipelineLayoutDescription sparse = StorageBufferDescription(0, {0, 2, 3});
  EXPECT_EQ(sparse.BindingNumber(1), 2u);
  EXPECT_EQ(sparse.IndexOfBinding(0), 0u);
  EXPECT_EQ(sparse.IndexOfBinding(3), 2u);
  EXPECT_THROW(sparse.IndexOfBinding(1), std::out_of_range);
}

TEST(VulkanPipelineLayout, RejectsPushConstantsOffAWordOrBeyondTheDeviceLimit) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const std::uint32_t limit = device->handles().limits().maxPushConstantsSize;
  EXPECT_THROW(VulkanPipelineLayout(device->handles(), StorageBufferDescription(6, {})),
               std::invalid_argument);
  EXPECT_THROW(VulkanPipelineLayout(device->handles(), StorageBufferDescription(limit + 4, {})),
               std::invalid_argument);
  EXPECT_THROW(VulkanPipelineLayout(device->handles(), StorageBufferDescription(0, {0, 1})),
               std::invalid_argument);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

TEST(VulkanPipelineLayout, CreatesAPushDescriptorLayoutAndChecksPushConstantSizes) {
  VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanPipelineLayout layout(device->handles(), StorageBufferDescription(8, {0, 2, 3}));
  EXPECT_NE(layout.layout(), VK_NULL_HANDLE);
  EXPECT_NE(layout.set_layout(), VK_NULL_HANDLE);
  EXPECT_EQ(&layout.handles(), &device->handles());
  EXPECT_EQ(layout.description().push_constant_bytes(), 8u);
  EXPECT_EQ(layout.description().binding_numbers(), std::vector<std::uint32_t>({0, 2, 3}));
  const std::uint32_t constants[2] = {1, 2};
  EXPECT_THROW(layout.PushConstants(VK_NULL_HANDLE, constants, 4), std::invalid_argument);

  VulkanPipelineLayoutDescription graphics;
  graphics.set_bindings({VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE});
  graphics.set_stages(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);
  const VulkanPipelineLayout without_constants(device->handles(), graphics);
  EXPECT_NE(without_constants.layout(), VK_NULL_HANDLE);
  EXPECT_NO_THROW(without_constants.PushConstants(VK_NULL_HANDLE, nullptr, 0));
  EXPECT_THROW(without_constants.PushConstants(VK_NULL_HANDLE, constants, 8),
               std::invalid_argument);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::vulkan
