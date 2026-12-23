#include "infrastructure/vulkan/command/vulkan_queue_set.h"

namespace phase::infrastructure::vulkan {

VulkanQueueSet::VulkanQueueSet(const VulkanDeviceHandles& handles)
    : interactive_(std::make_unique<VulkanQueue>(handles, VulkanQueueRole::kInteractive)) {
  if (handles.background_queue() != VK_NULL_HANDLE) {
    background_ = std::make_unique<VulkanQueue>(handles, VulkanQueueRole::kBackground);
  }
}

VulkanQueue& VulkanQueueSet::Get(VulkanQueueRole role) {
  return role == VulkanQueueRole::kBackground && background_ != nullptr ? *background_
                                                                        : *interactive_;
}

bool VulkanQueueSet::has_separate_background_queue() const {
  return background_ != nullptr;
}

void VulkanQueueSet::WaitIdle() const {
  interactive_->WaitIdle();
  if (background_ != nullptr) {
    background_->WaitIdle();
  }
}

}  // namespace phase::infrastructure::vulkan
