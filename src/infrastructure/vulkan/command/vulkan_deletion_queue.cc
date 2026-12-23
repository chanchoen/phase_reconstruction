#include "infrastructure/vulkan/command/vulkan_deletion_queue.h"

namespace phase::infrastructure::vulkan {

std::size_t VulkanDeletionQueue::Collect(std::uint64_t completed_value) {
  std::vector<Entry> released;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Entry> kept;
    for (auto& entry : entries_) {
      (entry.release_after_value <= completed_value ? released : kept).push_back(std::move(entry));
    }
    entries_ = std::move(kept);
  }
  return released.size();
}

void VulkanDeletionQueue::ReleaseAll() {
  std::vector<Entry> released;
  std::lock_guard<std::mutex> lock(mutex_);
  released = std::move(entries_);
  entries_.clear();
}

std::size_t VulkanDeletionQueue::pending_count() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return entries_.size();
}

}  // namespace phase::infrastructure::vulkan
