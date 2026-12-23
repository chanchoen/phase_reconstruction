#ifndef INFRASTRUCTURE_VULKAN_RUNTIME_VULKAN_DEVICE_H_
#define INFRASTRUCTURE_VULKAN_RUNTIME_VULKAN_DEVICE_H_

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "infrastructure/vulkan/command/vulkan_deletion_queue.h"
#include "infrastructure/vulkan/command/vulkan_queue_set.h"
#include "infrastructure/vulkan/device/vulkan_device_context.h"
#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/memory/vulkan_allocator.h"
#include "infrastructure/vulkan/pipeline/vulkan_pipeline_cache.h"

namespace phase::infrastructure::vulkan {

class VulkanDevice {
 public:
  static std::unique_ptr<VulkanDevice> Create(const VulkanDeviceOptions& options,
                                              std::string* unavailable_reason = nullptr);

  explicit VulkanDevice(std::unique_ptr<VulkanDeviceContext> context,
                        const std::vector<std::uint8_t>& pipeline_cache_data = {},
                        std::filesystem::path pipeline_cache_path = {});
  ~VulkanDevice();
  VulkanDevice(const VulkanDevice&) = delete;
  VulkanDevice& operator=(const VulkanDevice&) = delete;

  VulkanDeviceContext& context() const;
  const std::string& device_name() const;
  int validation_error_count() const;
  const VulkanDeviceHandles& handles() const;
  const VulkanAllocator& allocator() const;
  VulkanQueue& queue(VulkanQueueRole role = VulkanQueueRole::kInteractive) const;
  VulkanQueueSet& queues() const;
  VkPipelineCache pipeline_cache() const;
  std::vector<std::uint8_t> PipelineCacheData() const;

  template <typename Resource>
  void Retire(Resource&& resource, VulkanQueueRole role = VulkanQueueRole::kInteractive) {
    DeletionQueueFor(role).Defer(std::forward<Resource>(resource),
                                 queues_->Get(role).LastSubmittedValue() + 1);
  }
  void CollectRetired();
  void WaitIdle() const;

  static std::filesystem::path PipelineCachePath(const VulkanDeviceContext& context,
                                                 const std::string& name);
  const std::filesystem::path& pipeline_cache_path() const;
  bool SavePipelineCache() const noexcept;

 private:
  static std::vector<std::uint8_t> ReadPipelineCache(const std::filesystem::path& path);

  VulkanDeletionQueue& DeletionQueueFor(VulkanQueueRole role) const;

  std::unique_ptr<VulkanDeviceContext> context_;
  std::unique_ptr<VulkanAllocator> allocator_;
  std::unique_ptr<VulkanQueueSet> queues_;
  std::unique_ptr<VulkanPipelineCache> pipeline_cache_;
  std::unique_ptr<VulkanDeletionQueue> deletion_queue_;
  std::unique_ptr<VulkanDeletionQueue> background_deletion_queue_;
  std::filesystem::path pipeline_cache_path_;
  static constexpr int kHexDigitBits_ = 4;
  static constexpr unsigned kHexDigitMask_ = 0x0fu;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_RUNTIME_VULKAN_DEVICE_H_
