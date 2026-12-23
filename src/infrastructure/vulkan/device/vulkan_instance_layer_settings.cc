#include "infrastructure/vulkan/device/vulkan_instance_layer_settings.h"

namespace phase::infrastructure::vulkan {

VulkanInstanceLayerSettings::VulkanInstanceLayerSettings(
    const VulkanInstanceExtensionSelection& selection, bool uses_metal_argument_buffers) {
  if (selection.uses_layer_settings()) {
    settings_.push_back(LayerSetting(kValidationLayerName_, "check_shaders_caching",
                                     VK_LAYER_SETTING_TYPE_BOOL32_EXT, &shader_caching_));
  }
  if (selection.configures_driver()) {
    settings_.push_back(LayerSetting(kMoltenVkLayerName_, "MVK_CONFIG_FAST_MATH_ENABLED",
                                     VK_LAYER_SETTING_TYPE_INT32_EXT, &moltenvk_fast_math_));
  }
  if (selection.configures_driver() && !uses_metal_argument_buffers) {
    settings_.push_back(LayerSetting(kMoltenVkLayerName_, "MVK_CONFIG_USE_METAL_ARGUMENT_BUFFERS",
                                     VK_LAYER_SETTING_TYPE_INT32_EXT, &moltenvk_argument_buffers_));
  }
}

VkLayerSettingEXT VulkanInstanceLayerSettings::LayerSetting(const char* layer_name,
                                                            const char* setting_name,
                                                            VkLayerSettingTypeEXT type,
                                                            const void* value) {
  VkLayerSettingEXT setting{};
  setting.pLayerName = layer_name;
  setting.pSettingName = setting_name;
  setting.type = type;
  setting.valueCount = 1;
  setting.pValues = value;
  return setting;
}

const std::vector<VkLayerSettingEXT>& VulkanInstanceLayerSettings::settings() const {
  return settings_;
}

}  // namespace phase::infrastructure::vulkan
