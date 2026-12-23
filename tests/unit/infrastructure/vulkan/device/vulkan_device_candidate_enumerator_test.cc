#include "infrastructure/vulkan/device/vulkan_device_candidate_enumerator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

static VKAPI_ATTR VkResult VKAPI_CALL FindNoDevice(VkInstance, std::uint32_t*, VkPhysicalDevice*) {
  return VK_ERROR_INITIALIZATION_FAILED;
}

TEST(VulkanDeviceCandidateEnumeratorTest, ADriverWithoutADeviceGivesNoCandidates) {
  VulkanDeviceHandles handles;
  handles.instance_functions().vkEnumeratePhysicalDevices = &FindNoDevice;
  EXPECT_TRUE(VulkanDeviceCandidateEnumerator::Run(handles).empty());
}

TEST(VulkanDeviceCandidateEnumeratorTest, DescribesTheSelectedDeviceAsSuitable) {
  VulkanDeviceContext* context = vulkan::test_support::SharedVulkanContext();
  if (context == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanDeviceHandles& handles = context->handles();
  const std::vector<VulkanDeviceCandidate> candidates =
      VulkanDeviceCandidateEnumerator::Run(handles);
  ASSERT_FALSE(candidates.empty());
  bool has_selected = false;
  for (const auto& candidate : candidates) {
    if (candidate.physical_device() != handles.physical_device()) {
      continue;
    }
    has_selected = true;
    EXPECT_EQ(candidate.description().name(), context->device_name());
    EXPECT_EQ(candidate.description().device_uuid(), context->device().device_uuid());
    EXPECT_TRUE(candidate.description().unsuitable_reason().empty());
    const VulkanDeviceCapabilities& capabilities = candidate.capabilities();
    EXPECT_TRUE(capabilities.has_graphics_compute_queue());
    EXPECT_GT(candidate.queue_count(), 0u);
    EXPECT_EQ(candidate.queue_family_index(), handles.queue_family_index());
    EXPECT_EQ(capabilities.subgroup_size(), handles.subgroup().size());
    EXPECT_LE(capabilities.min_subgroup_size(), capabilities.subgroup_size());
    EXPECT_GE(capabilities.max_subgroup_size(), capabilities.subgroup_size());
  }
  EXPECT_TRUE(has_selected);
}

}  // namespace phase::infrastructure::vulkan
