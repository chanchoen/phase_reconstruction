#include "infrastructure/vulkan/command/vulkan_queue.h"

#include <stdexcept>

#include "infrastructure/vulkan/device/vulkan_result_validator.h"

namespace phase::infrastructure::vulkan {

VulkanQueue::VulkanQueue(const VulkanDeviceHandles& handles, VulkanQueueRole role)
    : handles_(handles), queue_(handles.QueueFor(role)) {
  VkSemaphoreTypeCreateInfo type_info{};
  type_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
  type_info.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
  type_info.initialValue = 0;
  VkSemaphoreCreateInfo semaphore_info{};
  semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
  semaphore_info.pNext = &type_info;
  VulkanResultValidator::Run(
      handles.functions().vkCreateSemaphore(handles.device(), &semaphore_info, nullptr, &timeline_),
      "vkCreateSemaphore");
}

VulkanQueue::~VulkanQueue() {
  if (timeline_ != VK_NULL_HANDLE) {
    try {
      WaitIdle();
    } catch (...) {}
    handles_.functions().vkDestroySemaphore(handles_.device(), timeline_, nullptr);
  }
}

std::uint64_t VulkanQueue::Submit(const std::vector<VkCommandBuffer>& command_buffers,
                                  const std::vector<VulkanSemaphoreWait>& waits,
                                  const std::vector<VulkanSemaphoreSignal>& signals) {
  std::vector<VkCommandBufferSubmitInfo> command_infos(command_buffers.size());
  for (std::size_t index = 0; index < command_buffers.size(); ++index) {
    command_infos[index].sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    command_infos[index].commandBuffer = command_buffers[index];
  }
  std::vector<VkSemaphoreSubmitInfo> wait_infos(waits.size());
  for (std::size_t index = 0; index < waits.size(); ++index) {
    wait_infos[index].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    wait_infos[index].semaphore = waits[index].semaphore();
    wait_infos[index].value = waits[index].value();
    wait_infos[index].stageMask = waits[index].stages();
  }
  std::lock_guard<std::mutex> lock(mutex_);
  const std::uint64_t value = last_submitted_ + 1;
  std::vector<VkSemaphoreSubmitInfo> signal_infos(signals.size() + 1);
  signal_infos[0].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
  signal_infos[0].semaphore = timeline_;
  signal_infos[0].value = value;
  signal_infos[0].stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
  for (std::size_t index = 0; index < signals.size(); ++index) {
    signal_infos[index + 1].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    signal_infos[index + 1].semaphore = signals[index].semaphore();
    signal_infos[index + 1].value = signals[index].value();
    signal_infos[index + 1].stageMask = signals[index].stages();
  }
  VkSubmitInfo2 submit_info{};
  submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
  submit_info.waitSemaphoreInfoCount = static_cast<std::uint32_t>(wait_infos.size());
  submit_info.pWaitSemaphoreInfos = wait_infos.data();
  submit_info.commandBufferInfoCount = static_cast<std::uint32_t>(command_infos.size());
  submit_info.pCommandBufferInfos = command_infos.data();
  submit_info.signalSemaphoreInfoCount = static_cast<std::uint32_t>(signal_infos.size());
  submit_info.pSignalSemaphoreInfos = signal_infos.data();
  VulkanResultValidator::Run(
      handles_.functions().vkQueueSubmit2(queue_, 1, &submit_info, VK_NULL_HANDLE),
      "vkQueueSubmit2");
  last_submitted_ = value;
  return value;
}

void VulkanQueue::Wait(std::uint64_t value) const {
  if (value == 0) {
    return;
  }
  VkSemaphoreWaitInfo wait_info{};
  wait_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
  wait_info.semaphoreCount = 1;
  wait_info.pSemaphores = &timeline_;
  wait_info.pValues = &value;
  const VkResult result = handles_.functions().vkWaitSemaphores(handles_.device(), &wait_info,
                                                                kWaitTimeoutNanoseconds_);
  if (result == VK_TIMEOUT) {
    throw std::runtime_error("The Vulkan device did not finish the submitted work in time.");
  }
  VulkanResultValidator::Run(result, "vkWaitSemaphores");
}

bool VulkanQueue::IsComplete(std::uint64_t value) const {
  return CompletedValue() >= value;
}

std::uint64_t VulkanQueue::CompletedValue() const {
  std::uint64_t value = 0;
  VulkanResultValidator::Run(
      handles_.functions().vkGetSemaphoreCounterValue(handles_.device(), timeline_, &value),
      "vkGetSemaphoreCounterValue");
  return value;
}

std::uint64_t VulkanQueue::LastSubmittedValue() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return last_submitted_;
}

void VulkanQueue::WaitIdle() const {
  Wait(LastSubmittedValue());
}

VulkanSemaphoreSignal::VulkanSemaphoreSignal(VkSemaphore semaphore, std::uint64_t value,
                                             VkPipelineStageFlags2 stages)
    : semaphore_(semaphore), value_(value), stages_(stages) {}

VkSemaphore VulkanSemaphoreSignal::semaphore() const {
  return semaphore_;
}

std::uint64_t VulkanSemaphoreSignal::value() const {
  return value_;
}

VkPipelineStageFlags2 VulkanSemaphoreSignal::stages() const {
  return stages_;
}

VulkanSemaphoreWait::VulkanSemaphoreWait(VkSemaphore semaphore, std::uint64_t value,
                                         VkPipelineStageFlags2 stages)
    : semaphore_(semaphore), value_(value), stages_(stages) {}

VkSemaphore VulkanSemaphoreWait::semaphore() const {
  return semaphore_;
}

std::uint64_t VulkanSemaphoreWait::value() const {
  return value_;
}

VkPipelineStageFlags2 VulkanSemaphoreWait::stages() const {
  return stages_;
}

VkSemaphore VulkanQueue::timeline() const {
  return timeline_;
}

VkQueue VulkanQueue::queue() const {
  return queue_;
}

const VulkanDeviceHandles& VulkanQueue::handles() const {
  return handles_;
}

}  // namespace phase::infrastructure::vulkan
