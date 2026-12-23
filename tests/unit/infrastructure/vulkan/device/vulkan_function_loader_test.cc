#include "infrastructure/vulkan/device/vulkan_function_loader.h"

#include <gtest/gtest.h>

#include <string>

#include "infrastructure/vulkan/device/vulkan_device_context.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::vulkan {

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL NoProcAddress(VkInstance, const char*) {
  return nullptr;
}

TEST(VulkanFunctionLoaderTest, ReportsTheFirstMissingFunctionOfEachTable) {
  VulkanDeviceHandles handles;
  VulkanFunctionLoader::LoadGlobalFunctions(&NoProcAddress, &handles.global_functions());
  EXPECT_EQ(handles.global_functions().vkGetInstanceProcAddr, &NoProcAddress);
  EXPECT_EQ(handles.global_functions().vkCreateInstance, nullptr);
  EXPECT_EQ(std::string(VulkanFunctionLoader::LoadInstanceFunctions(&handles)),
            "vkDestroyInstance");
  EXPECT_EQ(std::string(VulkanFunctionLoader::LoadDebugUtilsFunctions(&handles)),
            "vkCreateDebugUtilsMessengerEXT");
}

TEST(VulkanFunctionLoaderTest, LoadsEveryDeviceFunctionOfAWorkingDevice) {
  VulkanDeviceContext* context = vulkan::test_support::SharedVulkanContext();
  if (context == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanDeviceHandles handles = context->handles();
  handles.set_functions(VulkanDeviceFunctions{});
  EXPECT_EQ(VulkanFunctionLoader::LoadInstanceFunctions(&handles), nullptr);
  EXPECT_EQ(VulkanFunctionLoader::LoadDeviceFunctions(&handles), nullptr);
  EXPECT_EQ(handles.functions().vkQueueSubmit2, context->handles().functions().vkQueueSubmit2);
}

}  // namespace phase::infrastructure::vulkan
