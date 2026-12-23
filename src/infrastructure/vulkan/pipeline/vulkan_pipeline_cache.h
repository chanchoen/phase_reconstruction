#ifndef INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_PIPELINE_CACHE_H_
#define INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_PIPELINE_CACHE_H_

#include <cstdint>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

class VulkanPipelineCache {
 public:
  VulkanPipelineCache(const VulkanDeviceHandles& handles,
                      const std::vector<std::uint8_t>& initial_data = {});
  ~VulkanPipelineCache();
  VulkanPipelineCache(const VulkanPipelineCache&) = delete;
  VulkanPipelineCache& operator=(const VulkanPipelineCache&) = delete;

  VkPipelineCache cache() const;
  std::vector<std::uint8_t> Data() const;

 private:
  const VulkanDeviceHandles& handles_;
  VkPipelineCache cache_ = VK_NULL_HANDLE;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_PIPELINE_VULKAN_PIPELINE_CACHE_H_
