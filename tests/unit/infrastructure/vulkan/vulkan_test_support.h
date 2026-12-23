#ifndef TEST_UNIT_INFRASTRUCTURE_VULKAN_VULKAN_TEST_SUPPORT_H_
#define TEST_UNIT_INFRASTRUCTURE_VULKAN_VULKAN_TEST_SUPPORT_H_

#include <cstdio>
#include <memory>
#include <string>

#include "infrastructure/vulkan/device/vulkan_device_context.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::vulkan::test_support {

struct SharedVulkanDevice {
  std::unique_ptr<VulkanDevice> device;
  std::string unavailable_reason;
};

inline SharedVulkanDevice CreateValidatedVulkanDevice(const VulkanDeviceOptions& base_options) {
  SharedVulkanDevice device;
  VulkanDeviceOptions options = base_options;
  options.set_enable_validation(true);
  device.device = VulkanDevice::Create(options, &device.unavailable_reason);
  if (device.device != nullptr) {
    std::printf("[ vulkan   ] %s\n", device.device->device_name().c_str());
  }
  return device;
}

inline const SharedVulkanDevice& SharedVulkan() {
  static const SharedVulkanDevice device = CreateValidatedVulkanDevice(VulkanDeviceOptions{});
  return device;
}

inline VulkanDevice* SharedVulkanRenderDevice() {
  return SharedVulkan().device.get();
}

inline VulkanDeviceContext* SharedVulkanContext() {
  VulkanDevice* device = SharedVulkanRenderDevice();
  return device == nullptr ? nullptr : &device->context();
}

inline bool SharedVulkanFusesArithmetic() {
  const VulkanDevice* device = SharedVulkan().device.get();
  return device != nullptr && device->handles().driver_id() == VK_DRIVER_ID_MOLTENVK;
}

inline std::string SharedVulkanUnavailableReason() {
  return "Vulkan is unavailable on this host: " + SharedVulkan().unavailable_reason;
}

inline std::string ValidationReport(const VulkanDeviceContext& context) {
  std::string report;
  for (const auto& error : context.validation_errors()) {
    report += error + "\n";
  }
  return report;
}

inline std::string ValidationReport(const VulkanDevice& device) {
  return ValidationReport(device.context());
}

}  // namespace phase::infrastructure::vulkan::test_support

#endif  // TEST_UNIT_INFRASTRUCTURE_VULKAN_VULKAN_TEST_SUPPORT_H_
