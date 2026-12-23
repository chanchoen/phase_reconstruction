#ifndef INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_FRAME_RING_H_
#define INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_FRAME_RING_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/command/vulkan_queue.h"

namespace phase::infrastructure::vulkan {

class VulkanFrameRing {
 public:
  static constexpr std::size_t kDefaultFramesInFlight_ = 2;

  VulkanFrameRing(VulkanQueue& queue, std::size_t frames_in_flight = kDefaultFramesInFlight_);
  ~VulkanFrameRing();
  VulkanFrameRing(const VulkanFrameRing&) = delete;
  VulkanFrameRing& operator=(const VulkanFrameRing&) = delete;

  VkCommandBuffer Begin();
  std::uint64_t Submit(const std::vector<VulkanSemaphoreWait>& waits = {},
                       const std::vector<VulkanSemaphoreSignal>& signals = {});
  std::uint64_t SubmitAndWait();
  void WaitAll() const;
  void Wait(std::uint64_t ring_value) const;
  std::uint64_t CompletedValue() const;

  bool is_recording() const;
  std::size_t slot() const;
  std::size_t frames_in_flight() const;
  std::uint64_t recording_value() const;
  std::uint64_t last_submitted_value() const;
  VulkanQueue& queue() const;

 private:
  static constexpr std::uint64_t kWaitTimeoutNanoseconds_ = 30'000'000'000ull;

  struct Frame {
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer command_buffer = VK_NULL_HANDLE;
    std::uint64_t submitted_value = 0;
  };

  void Release() noexcept;

  VulkanQueue& queue_;
  VkSemaphore timeline_ = VK_NULL_HANDLE;
  std::vector<Frame> frames_;
  std::size_t slot_ = 0;
  bool is_recording_ = false;
  std::uint64_t next_value_ = 1;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_COMMAND_VULKAN_FRAME_RING_H_
