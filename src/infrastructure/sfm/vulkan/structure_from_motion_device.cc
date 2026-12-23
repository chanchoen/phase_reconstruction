#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace phase::infrastructure::sfm {

StructureFromMotionDevice::StructureFromMotionDevice(std::shared_ptr<vulkan::VulkanDevice> device)
    : device_(std::move(device)) {}

std::shared_ptr<vulkan::VulkanDevice> StructureFromMotionDevice::Acquire() {
  const std::lock_guard<std::mutex> lock(mutex_);
  if (device_ != nullptr) {
    return device_;
  }
  vulkan::VulkanDeviceOptions options;
  options.set_pipeline_cache_name(kPipelineCacheName_);
  std::string reason;
  device_ = vulkan::VulkanDevice::Create(options, &reason);
  if (device_ == nullptr) {
    throw std::runtime_error("Solving poses needs a Vulkan 1.3 GPU, and none is usable" +
                             (reason.empty() ? std::string(".") : ": " + reason));
  }
  return device_;
}

}  // namespace phase::infrastructure::sfm
