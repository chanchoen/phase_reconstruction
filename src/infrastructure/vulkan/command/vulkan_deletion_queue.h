#ifndef INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_DELETION_QUEUE_H_
#define INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_DELETION_QUEUE_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <type_traits>
#include <utility>
#include <vector>

namespace phase::infrastructure::vulkan {

class VulkanDeletionQueue {
 public:
  VulkanDeletionQueue() = default;
  ~VulkanDeletionQueue() = default;
  VulkanDeletionQueue(const VulkanDeletionQueue&) = delete;
  VulkanDeletionQueue& operator=(const VulkanDeletionQueue&) = delete;

  template <typename Resource>
  void Defer(Resource&& resource, std::uint64_t release_after_value) {
    static_assert(!std::is_lvalue_reference_v<Resource>, "Defer takes ownership: pass an rvalue.");
    std::lock_guard<std::mutex> lock(mutex_);
    entries_.push_back({release_after_value, std::make_unique<Holder<std::decay_t<Resource>>>(
                                                 std::forward<Resource>(resource))});
  }

  std::size_t Collect(std::uint64_t completed_value);

  void ReleaseAll();

  std::size_t pending_count() const;

 private:
  struct HolderBase {
    virtual ~HolderBase() = default;
  };
  template <typename Resource>
  struct Holder : HolderBase {
    explicit Holder(Resource&& held) : resource(std::move(held)) {}
    Resource resource;
  };
  struct Entry {
    std::uint64_t release_after_value = 0;
    std::unique_ptr<HolderBase> holder;
  };

  mutable std::mutex mutex_;
  std::vector<Entry> entries_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_DELETION_QUEUE_H_
