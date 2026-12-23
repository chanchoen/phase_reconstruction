#ifndef INFRASTRUCTURE_SFM_VULKAN_STRUCTURE_FROM_MOTION_DEVICE_H_
#define INFRASTRUCTURE_SFM_VULKAN_STRUCTURE_FROM_MOTION_DEVICE_H_

#include <memory>
#include <mutex>

#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::sfm {

class StructureFromMotionDevice {
 public:
  StructureFromMotionDevice() = default;
  explicit StructureFromMotionDevice(std::shared_ptr<vulkan::VulkanDevice> device);

  std::shared_ptr<vulkan::VulkanDevice> Acquire();

 private:
  static constexpr const char* kPipelineCacheName_ = "sfm";

  std::mutex mutex_;
  std::shared_ptr<vulkan::VulkanDevice> device_;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_STRUCTURE_FROM_MOTION_DEVICE_H_
