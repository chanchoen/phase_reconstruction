#include "infrastructure/vulkan/device/vulkan_extension_enumerator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_device_baseline_checker.h"
#include "infrastructure/vulkan/device/vulkan_device_context.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

static int incomplete_counts_left = 0;
static int incomplete_fills_left = 0;
static int enumerate_calls = 0;

static VKAPI_ATTR VkResult VKAPI_CALL EnumerateOneExtension(const char*, std::uint32_t* count,
                                                            VkExtensionProperties* properties) {
  ++enumerate_calls;
  int& incomplete_left = properties == nullptr ? incomplete_counts_left : incomplete_fills_left;
  if (incomplete_left > 0) {
    --incomplete_left;
    return VK_INCOMPLETE;
  }
  *count = 1;
  if (properties != nullptr) {
    properties[0] = VkExtensionProperties{};
    std::memcpy(properties[0].extensionName, VK_KHR_SURFACE_EXTENSION_NAME,
                sizeof(VK_KHR_SURFACE_EXTENSION_NAME));
  }
  return VK_SUCCESS;
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL DriverWithOneExtension(VkInstance,
                                                                       const char* name) {
  if (std::strcmp(name, "vkEnumerateInstanceExtensionProperties") != 0) {
    return nullptr;
  }
  return reinterpret_cast<PFN_vkVoidFunction>(&EnumerateOneExtension);
}

static void AnswerIncomplete(int counts, int fills) {
  incomplete_counts_left = counts;
  incomplete_fills_left = fills;
  enumerate_calls = 0;
}

TEST(VulkanExtensionEnumeratorTest, AsksAgainWhenTheCountIsIncomplete) {
  AnswerIncomplete(1, 0);
  EXPECT_EQ(VulkanExtensionEnumerator::DriverInstanceExtensionNames(&DriverWithOneExtension),
            std::vector<std::string>{VK_KHR_SURFACE_EXTENSION_NAME});
  EXPECT_EQ(enumerate_calls, 3);
}

TEST(VulkanExtensionEnumeratorTest, AsksAgainWhenTheListChangesBeforeItIsFilled) {
  AnswerIncomplete(0, 2);
  EXPECT_EQ(VulkanExtensionEnumerator::DriverInstanceExtensionNames(&DriverWithOneExtension),
            std::vector<std::string>{VK_KHR_SURFACE_EXTENSION_NAME});
  EXPECT_EQ(enumerate_calls, 6);
}

TEST(VulkanExtensionEnumeratorTest, FailsWhenTheListStaysIncomplete) {
  AnswerIncomplete(100, 0);
  EXPECT_THROW(VulkanExtensionEnumerator::DriverInstanceExtensionNames(&DriverWithOneExtension),
               std::runtime_error);
}

TEST(VulkanExtensionEnumeratorTest, OffersEveryEnabledDeviceExtension) {
  VulkanDeviceContext* context = vulkan::test_support::SharedVulkanContext();
  if (context == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanDeviceHandles& handles = context->handles();
  const std::vector<std::string> offered =
      VulkanExtensionEnumerator::DeviceExtensionNames(handles, handles.physical_device());
  EXPECT_NE(std::find(offered.begin(), offered.end(),
                      VulkanDeviceBaselineChecker::kPushDescriptorExtension_),
            offered.end());
  for (const auto& name : offered) {
    EXPECT_FALSE(name.empty());
  }
}

TEST(VulkanExtensionEnumeratorTest, FindsNoUnknownLayer) {
  VulkanDeviceContext* context = vulkan::test_support::SharedVulkanContext();
  if (context == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const VulkanDeviceHandles& handles = context->handles();
  EXPECT_FALSE(VulkanExtensionEnumerator::IsLayerAvailable(handles, "VK_LAYER_phase_missing"));
}

TEST(VulkanExtensionEnumeratorTest, OffersTheEnabledInstanceExtensions) {
  VulkanDeviceContext* context = vulkan::test_support::SharedVulkanContext();
  if (context == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const std::vector<std::string> offered =
      VulkanExtensionEnumerator::InstanceExtensionNames(context->handles(), nullptr);
  for (const auto& name : offered) {
    EXPECT_FALSE(name.empty());
  }
  if (context->has_instance_extension(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME) &&
      !context->validation_enabled()) {
    EXPECT_NE(std::find(offered.begin(), offered.end(), VK_EXT_LAYER_SETTINGS_EXTENSION_NAME),
              offered.end());
  }
}

}  // namespace phase::infrastructure::vulkan
