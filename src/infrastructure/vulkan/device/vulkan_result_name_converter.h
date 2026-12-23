#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_RESULT_NAME_CONVERTER_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_RESULT_NAME_CONVERTER_H_

#include <string>

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanResultNameConverter {
 public:
  static std::string Run(VkResult result);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_RESULT_NAME_CONVERTER_H_
