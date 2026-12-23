#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_INSTANCE_LAYER_SETTINGS_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_INSTANCE_LAYER_SETTINGS_H_

#include <cstdint>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_instance_extension_calculator.h"
#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanInstanceLayerSettings {
 public:
  static constexpr const char* kValidationLayerName_ = "VK_LAYER_KHRONOS_validation";
  static constexpr const char* kMoltenVkLayerName_ = "MoltenVK";
  static constexpr std::int32_t kMoltenVkFastMathAlways_ = 1;
  static constexpr std::int32_t kMoltenVkArgumentBuffersNever_ = 0;

  VulkanInstanceLayerSettings(const VulkanInstanceExtensionSelection& selection,
                              bool uses_metal_argument_buffers);
  VulkanInstanceLayerSettings(const VulkanInstanceLayerSettings&) = delete;
  VulkanInstanceLayerSettings& operator=(const VulkanInstanceLayerSettings&) = delete;

  const std::vector<VkLayerSettingEXT>& settings() const;

 private:
  static VkLayerSettingEXT LayerSetting(const char* layer_name, const char* setting_name,
                                        VkLayerSettingTypeEXT type, const void* value);

  const VkBool32 shader_caching_ = VK_FALSE;
  const std::int32_t moltenvk_fast_math_ = kMoltenVkFastMathAlways_;
  const std::int32_t moltenvk_argument_buffers_ = kMoltenVkArgumentBuffersNever_;
  std::vector<VkLayerSettingEXT> settings_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_INSTANCE_LAYER_SETTINGS_H_
