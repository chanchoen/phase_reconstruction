#include "infrastructure/vulkan/pipeline/vulkan_pipeline_cache.h"

#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

VulkanPipelineCache::VulkanPipelineCache(const VulkanDeviceHandles& handles,
                                         const std::vector<std::uint8_t>& initial_data)
    : handles_(handles) {
  VkPipelineCacheCreateInfo cache_info{};
  cache_info.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
  cache_info.initialDataSize = initial_data.size();
  cache_info.pInitialData = initial_data.empty() ? nullptr : initial_data.data();
  VkResult result =
      handles.functions().vkCreatePipelineCache(handles.device(), &cache_info, nullptr, &cache_);
  if (result != VK_SUCCESS && !initial_data.empty()) {
    cache_info.initialDataSize = 0;
    cache_info.pInitialData = nullptr;
    result =
        handles.functions().vkCreatePipelineCache(handles.device(), &cache_info, nullptr, &cache_);
  }
  VulkanResultValidator::Run(result, "vkCreatePipelineCache");
}

VulkanPipelineCache::~VulkanPipelineCache() {
  if (cache_ != VK_NULL_HANDLE) {
    handles_.functions().vkDestroyPipelineCache(handles_.device(), cache_, nullptr);
  }
}

std::vector<std::uint8_t> VulkanPipelineCache::Data() const {
  std::size_t size = 0;
  VulkanResultValidator::Run(
      handles_.functions().vkGetPipelineCacheData(handles_.device(), cache_, &size, nullptr),
      "vkGetPipelineCacheData");
  std::vector<std::uint8_t> data(size);
  const VkResult result =
      handles_.functions().vkGetPipelineCacheData(handles_.device(), cache_, &size, data.data());
  if (result != VK_INCOMPLETE) {
    VulkanResultValidator::Run(result, "vkGetPipelineCacheData");
  }
  data.resize(size);
  return data;
}

VkPipelineCache VulkanPipelineCache::cache() const {
  return cache_;
}

}  // namespace phase::infrastructure::vulkan
