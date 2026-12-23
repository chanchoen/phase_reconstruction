#ifndef INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_QUEUE_SET_H_
#define INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_QUEUE_SET_H_

#include <memory>

#include "infrastructure/vulkan/command/vulkan_queue.h"
#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

class VulkanQueueSet {
 public:
  explicit VulkanQueueSet(const VulkanDeviceHandles& handles);

  VulkanQueue& Get(VulkanQueueRole role);
  bool has_separate_background_queue() const;

  void WaitIdle() const;

 private:
  std::unique_ptr<VulkanQueue> interactive_;
  std::unique_ptr<VulkanQueue> background_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_QUEUE_SET_H_
