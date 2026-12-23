#include "infrastructure/vulkan/command/vulkan_frame_ring.h"

#include <stdexcept>

#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

VulkanFrameRing::VulkanFrameRing(VulkanQueue& queue, std::size_t frames_in_flight)
    : queue_(queue), frames_(frames_in_flight) {
  if (frames_in_flight == 0) {
    throw std::invalid_argument("A frame ring needs at least one frame.");
  }
  const VulkanDeviceHandles& handles = queue.handles();
  try {
    VkSemaphoreTypeCreateInfo type_info{};
    type_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
    type_info.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    VkSemaphoreCreateInfo semaphore_info{};
    semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    semaphore_info.pNext = &type_info;
    VulkanResultValidator::Run(handles.functions().vkCreateSemaphore(
                                   handles.device(), &semaphore_info, nullptr, &timeline_),
                               "vkCreateSemaphore");
    for (auto& frame : frames_) {
      VkCommandPoolCreateInfo pool_info{};
      pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
      pool_info.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
      pool_info.queueFamilyIndex = handles.queue_family_index();
      VulkanResultValidator::Run(handles.functions().vkCreateCommandPool(
                                     handles.device(), &pool_info, nullptr, &frame.pool),
                                 "vkCreateCommandPool");
      VkCommandBufferAllocateInfo allocate_info{};
      allocate_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
      allocate_info.commandPool = frame.pool;
      allocate_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
      allocate_info.commandBufferCount = 1;
      VulkanResultValidator::Run(handles.functions().vkAllocateCommandBuffers(
                                     handles.device(), &allocate_info, &frame.command_buffer),
                                 "vkAllocateCommandBuffers");
    }
  } catch (...) {
    Release();
    throw;
  }
}

VulkanFrameRing::~VulkanFrameRing() {
  Release();
}

VkCommandBuffer VulkanFrameRing::Begin() {
  is_recording_ = false;
  const VulkanDeviceHandles& handles = queue_.handles();
  Frame& frame = frames_[slot_];
  Wait(frame.submitted_value);
  VulkanResultValidator::Run(
      handles.functions().vkResetCommandPool(handles.device(), frame.pool, 0),
      "vkResetCommandPool");
  VkCommandBufferBeginInfo begin_info{};
  begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  VulkanResultValidator::Run(
      handles.functions().vkBeginCommandBuffer(frame.command_buffer, &begin_info),
      "vkBeginCommandBuffer");
  is_recording_ = true;
  return frame.command_buffer;
}

std::uint64_t VulkanFrameRing::Submit(const std::vector<VulkanSemaphoreWait>& waits,
                                      const std::vector<VulkanSemaphoreSignal>& signals) {
  if (!is_recording_) {
    throw std::logic_error("Nothing to submit: begin a frame first.");
  }
  Frame& frame = frames_[slot_];
  is_recording_ = false;
  VulkanResultValidator::Run(queue_.handles().functions().vkEndCommandBuffer(frame.command_buffer),
                             "vkEndCommandBuffer");
  std::vector<VulkanSemaphoreSignal> all_signals = signals;
  all_signals.push_back({timeline_, next_value_, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT});
  queue_.Submit({frame.command_buffer}, waits, all_signals);
  frame.submitted_value = next_value_;
  ++next_value_;
  slot_ = (slot_ + 1) % frames_.size();
  return frame.submitted_value;
}

std::uint64_t VulkanFrameRing::SubmitAndWait() {
  const std::uint64_t value = Submit();
  Wait(value);
  return value;
}

void VulkanFrameRing::WaitAll() const {
  Wait(next_value_ - 1);
}

void VulkanFrameRing::Wait(std::uint64_t ring_value) const {
  if (ring_value == 0 || timeline_ == VK_NULL_HANDLE) {
    return;
  }
  VkSemaphoreWaitInfo wait_info{};
  wait_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
  wait_info.semaphoreCount = 1;
  wait_info.pSemaphores = &timeline_;
  wait_info.pValues = &ring_value;
  const VulkanDeviceHandles& handles = queue_.handles();
  const VkResult result =
      handles.functions().vkWaitSemaphores(handles.device(), &wait_info, kWaitTimeoutNanoseconds_);
  if (result == VK_TIMEOUT) {
    throw std::runtime_error("The Vulkan device did not finish the submitted work in time.");
  }
  VulkanResultValidator::Run(result, "vkWaitSemaphores");
}

std::uint64_t VulkanFrameRing::CompletedValue() const {
  std::uint64_t value = 0;
  const VulkanDeviceHandles& handles = queue_.handles();
  VulkanResultValidator::Run(
      handles.functions().vkGetSemaphoreCounterValue(handles.device(), timeline_, &value),
      "vkGetSemaphoreCounterValue");
  return value;
}

void VulkanFrameRing::Release() noexcept {
  const VulkanDeviceHandles& handles = queue_.handles();
  try {
    WaitAll();
  } catch (...) {}
  for (auto& frame : frames_) {
    if (frame.pool != VK_NULL_HANDLE) {
      handles.functions().vkDestroyCommandPool(handles.device(), frame.pool, nullptr);
      frame.pool = VK_NULL_HANDLE;
      frame.command_buffer = VK_NULL_HANDLE;
    }
  }
  if (timeline_ != VK_NULL_HANDLE) {
    handles.functions().vkDestroySemaphore(handles.device(), timeline_, nullptr);
    timeline_ = VK_NULL_HANDLE;
  }
}

bool VulkanFrameRing::is_recording() const {
  return is_recording_;
}

std::size_t VulkanFrameRing::slot() const {
  return slot_;
}

std::size_t VulkanFrameRing::frames_in_flight() const {
  return frames_.size();
}

std::uint64_t VulkanFrameRing::recording_value() const {
  return next_value_;
}

std::uint64_t VulkanFrameRing::last_submitted_value() const {
  return next_value_ - 1;
}

VulkanQueue& VulkanFrameRing::queue() const {
  return queue_;
}

}  // namespace phase::infrastructure::vulkan
