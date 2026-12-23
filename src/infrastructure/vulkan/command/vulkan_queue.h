#ifndef INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_QUEUE_H_
#define INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_QUEUE_H_

#include <cstdint>
#include <mutex>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/device/vulkan_device_handles.h"

namespace phase::infrastructure::vulkan {

class VulkanSemaphoreWait {
 public:
  VulkanSemaphoreWait() = default;
  VulkanSemaphoreWait(VkSemaphore semaphore, std::uint64_t value = 0,
                      VkPipelineStageFlags2 stages = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT);
  VkSemaphore semaphore() const;
  std::uint64_t value() const;
  VkPipelineStageFlags2 stages() const;

 private:
  VkSemaphore semaphore_ = VK_NULL_HANDLE;
  std::uint64_t value_ = 0;
  VkPipelineStageFlags2 stages_ = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
};

class VulkanSemaphoreSignal {
 public:
  VulkanSemaphoreSignal() = default;
  VulkanSemaphoreSignal(VkSemaphore semaphore, std::uint64_t value = 0,
                        VkPipelineStageFlags2 stages = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT);
  VkSemaphore semaphore() const;
  std::uint64_t value() const;
  VkPipelineStageFlags2 stages() const;

 private:
  VkSemaphore semaphore_ = VK_NULL_HANDLE;
  std::uint64_t value_ = 0;
  VkPipelineStageFlags2 stages_ = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
};

class VulkanQueue {
 public:
  VulkanQueue(const VulkanDeviceHandles& handles, VulkanQueueRole role);
  ~VulkanQueue();
  VulkanQueue(const VulkanQueue&) = delete;
  VulkanQueue& operator=(const VulkanQueue&) = delete;

  std::uint64_t Submit(const std::vector<VkCommandBuffer>& command_buffers,
                       const std::vector<VulkanSemaphoreWait>& waits = {},
                       const std::vector<VulkanSemaphoreSignal>& signals = {});

  void Wait(std::uint64_t value) const;
  bool IsComplete(std::uint64_t value) const;
  std::uint64_t CompletedValue() const;
  std::uint64_t LastSubmittedValue() const;
  void WaitIdle() const;

  VkSemaphore timeline() const;
  VkQueue queue() const;
  const VulkanDeviceHandles& handles() const;

 private:
  static constexpr std::uint64_t kWaitTimeoutNanoseconds_ = 30'000'000'000ull;

  const VulkanDeviceHandles& handles_;
  VkQueue queue_ = VK_NULL_HANDLE;
  VkSemaphore timeline_ = VK_NULL_HANDLE;
  mutable std::mutex mutex_;
  std::uint64_t last_submitted_ = 0;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_QUEUE_H_
