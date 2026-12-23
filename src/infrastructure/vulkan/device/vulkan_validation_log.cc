#include "infrastructure/vulkan/device/vulkan_validation_log.h"

#include <utility>

namespace phase::infrastructure::vulkan {

VKAPI_ATTR VkBool32 VKAPI_CALL VulkanValidationLog::Record(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT types,
    const VkDebugUtilsMessengerCallbackDataEXT* data, void* user_data) {
  static_cast<void>(types);
  if (user_data == nullptr || (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) == 0) {
    return VK_FALSE;
  }
  std::string message = "Vulkan validation error";
  if (data != nullptr && data->pMessageIdName != nullptr) {
    message += std::string(" [") + data->pMessageIdName + "]";
  }
  if (data != nullptr && data->pMessage != nullptr) {
    message += std::string(": ") + data->pMessage;
  }
  static_cast<VulkanValidationLog*>(user_data)->AppendError(std::move(message));
  return VK_FALSE;
}

int VulkanValidationLog::error_count() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return error_count_;
}

std::vector<std::string> VulkanValidationLog::errors() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return errors_;
}

void VulkanValidationLog::AppendError(std::string message) {
  const std::lock_guard<std::mutex> lock(mutex_);
  ++error_count_;
  if (errors_.size() < kMaxKeptErrors_) {
    errors_.push_back(std::move(message));
  }
}

}  // namespace phase::infrastructure::vulkan
