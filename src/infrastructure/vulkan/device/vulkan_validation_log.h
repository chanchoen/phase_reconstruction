#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_VALIDATION_LOG_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_VALIDATION_LOG_H_

#include <cstddef>
#include <mutex>
#include <string>
#include <vector>

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanValidationLog {
 public:
  static VKAPI_ATTR VkBool32 VKAPI_CALL Record(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                               VkDebugUtilsMessageTypeFlagsEXT types,
                                               const VkDebugUtilsMessengerCallbackDataEXT* data,
                                               void* user_data);

  int error_count() const;
  std::vector<std::string> errors() const;

 private:
  static constexpr std::size_t kMaxKeptErrors_ = 64;

  void AppendError(std::string message);

  mutable std::mutex mutex_;
  int error_count_ = 0;
  std::vector<std::string> errors_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_VALIDATION_LOG_H_
