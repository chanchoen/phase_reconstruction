#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_RESULT_VALIDATOR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_RESULT_VALIDATOR_H_

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanResultValidator {
 public:
  static void Run(VkResult result, const char* operation);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_RESULT_VALIDATOR_H_
