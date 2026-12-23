#ifndef INFRASTRUCTURE_VULKAN_DEVICE_GPU_DEVICE_LOST_ERROR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_GPU_DEVICE_LOST_ERROR_H_

#include <stdexcept>

namespace phase::infrastructure::vulkan {

class GpuDeviceLostError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_GPU_DEVICE_LOST_ERROR_H_
