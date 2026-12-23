#include "infrastructure/vulkan/device/vulkan_result_validator.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "infrastructure/vulkan/device/gpu_device_lost_error.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanResultValidator, AcceptsSuccessAndThrowsTheNamedFailureOtherwise) {
  EXPECT_NO_THROW(VulkanResultValidator::Run(VK_SUCCESS, "vkCreateDevice"));
  try {
    VulkanResultValidator::Run(VK_ERROR_DEVICE_LOST, "vkQueueSubmit2");
    FAIL() << "VK_ERROR_DEVICE_LOST must throw.";
  } catch (const GpuDeviceLostError& error) {
    EXPECT_EQ(std::string(error.what()), "Vulkan vkQueueSubmit2 failed: VK_ERROR_DEVICE_LOST.");
  }
  try {
    VulkanResultValidator::Run(VK_ERROR_OUT_OF_DEVICE_MEMORY, "vkAllocateMemory");
    FAIL() << "VK_ERROR_OUT_OF_DEVICE_MEMORY must throw.";
  } catch (const GpuDeviceLostError&) {
    FAIL() << "Running out of memory is not a lost device.";
  } catch (const std::runtime_error& error) {
    EXPECT_EQ(std::string(error.what()),
              "Vulkan vkAllocateMemory failed: VK_ERROR_OUT_OF_DEVICE_MEMORY.");
  }
  EXPECT_THROW(VulkanResultValidator::Run(VK_TIMEOUT, "vkWaitForFences"), std::runtime_error);
  EXPECT_THROW(VulkanResultValidator::Run(VK_INCOMPLETE, "vkEnumeratePhysicalDevices"),
               std::runtime_error);
}

}  // namespace phase::infrastructure::vulkan
