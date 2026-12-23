#include "infrastructure/vulkan/device/vulkan_result_validator.h"

#include <stdexcept>
#include <string>

#include "infrastructure/vulkan/device/gpu_device_lost_error.h"
#include "infrastructure/vulkan/device/vulkan_result_name_converter.h"

namespace phase::infrastructure::vulkan {

void VulkanResultValidator::Run(VkResult result, const char* operation) {
  if (result == VK_SUCCESS) {
    return;
  }
  const std::string message = std::string("Vulkan ") + operation +
                              " failed: " + VulkanResultNameConverter::Run(result) + ".";
  if (result == VK_ERROR_DEVICE_LOST) {
    throw GpuDeviceLostError(message);
  }
  throw std::runtime_error(message);
}

}  // namespace phase::infrastructure::vulkan
