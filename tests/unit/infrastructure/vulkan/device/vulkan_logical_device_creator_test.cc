#include "infrastructure/vulkan/device/vulkan_logical_device_creator.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_device_baseline_checker.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanLogicalDeviceCreatorTest, CreatesASecondDeviceOnTheSelectedCandidate) {
  VulkanDeviceContext* context = vulkan::test_support::SharedVulkanContext();
  if (context == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanDeviceHandles& shared = context->handles();
  for (const auto& candidate : VulkanDeviceCandidateEnumerator::Run(shared)) {
    if (candidate.physical_device() != shared.physical_device()) {
      continue;
    }
    VulkanDeviceHandles handles;
    handles.set_global_functions(shared.global_functions());
    handles.set_instance_functions(shared.instance_functions());
    handles.set_instance(shared.instance());
    const std::vector<std::string> extensions =
        VulkanDeviceBaselineChecker::EnabledExtensions(candidate.capabilities(), {});
    VulkanLogicalDeviceCreator::Run(candidate, extensions, &handles);
    EXPECT_NE(handles.device(), VK_NULL_HANDLE);
    EXPECT_NE(handles.queue(), VK_NULL_HANDLE);
    EXPECT_EQ(handles.background_queue() != VK_NULL_HANDLE, candidate.queue_count() > 1);
    EXPECT_EQ(handles.physical_device(), shared.physical_device());
    EXPECT_EQ(handles.api_version(), shared.api_version());
    EXPECT_EQ(handles.has_memory_budget(), shared.has_memory_budget());
    static_cast<void>(handles.functions().vkDeviceWaitIdle(handles.device()));
    handles.functions().vkDestroyDevice(handles.device(), nullptr);
    return;
  }
  ADD_FAILURE() << "The selected device is not among the candidates.";
}

}  // namespace phase::infrastructure::vulkan
