#ifndef TEST_UNIT_TEST_SUPPORT_VULKAN_RASTERIZER_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_VULKAN_RASTERIZER_TEST_SUPPORT_H_

#include <memory>
#include <string>

#include "core/ports/reconstruction/splat_rasterizer_backend.h"
#include "infrastructure/splat/training/splat_rasterizer_with_vulkan.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::test_support {
inline std::shared_ptr<infrastructure::vulkan::VulkanDevice> SharedTrainingVulkanDevice() {
  infrastructure::vulkan::VulkanDevice* device =
      infrastructure::vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    return nullptr;
  }
  return std::shared_ptr<infrastructure::vulkan::VulkanDevice>(
      std::shared_ptr<infrastructure::vulkan::VulkanDevice>{}, device);
}

inline std::shared_ptr<core::ports::SplatRasterizerBackend> MakeVulkanRasterizer() {
  const std::shared_ptr<infrastructure::vulkan::VulkanDevice> device = SharedTrainingVulkanDevice();
  if (device == nullptr) {
    return nullptr;
  }
  return std::make_shared<infrastructure::splat::SplatRasterizerWithVulkan>(device);
}

inline std::string VulkanRasterizerUnavailableReason() {
  return infrastructure::vulkan::test_support::SharedVulkanUnavailableReason();
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_VULKAN_RASTERIZER_TEST_SUPPORT_H_
