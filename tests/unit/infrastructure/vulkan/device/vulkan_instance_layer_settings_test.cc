#include "infrastructure/vulkan/device/vulkan_instance_layer_settings.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "infrastructure/vulkan/device/vulkan_instance_extension_calculator.h"

namespace phase::infrastructure::vulkan {

struct VulkanInstanceLayerSettingsValues {
  static constexpr bool kUsesMetalArgumentBuffers_ = true;
  static constexpr bool kUsesNoMetalArgumentBuffers_ = false;
};

TEST(VulkanInstanceLayerSettingsTest, HasNoSettingsWithoutLayerSettingsOrDriver) {
  const VulkanInstanceLayerSettings settings(
      VulkanInstanceExtensionSelection(),
      VulkanInstanceLayerSettingsValues::kUsesMetalArgumentBuffers_);
  EXPECT_TRUE(settings.settings().empty());
}

TEST(VulkanInstanceLayerSettingsTest, OrdersValidationThenMoltenVkSettings) {
  VulkanInstanceExtensionSelection selection;
  selection.set_uses_layer_settings(true);
  selection.set_configures_driver(true);
  const VulkanInstanceLayerSettings settings(
      selection, VulkanInstanceLayerSettingsValues::kUsesNoMetalArgumentBuffers_);
  ASSERT_EQ(settings.settings().size(), 3u);
  EXPECT_EQ(std::string(settings.settings()[0].pLayerName),
            VulkanInstanceLayerSettings::kValidationLayerName_);
  EXPECT_EQ(std::string(settings.settings()[0].pSettingName), "check_shaders_caching");
  EXPECT_EQ(*static_cast<const VkBool32*>(settings.settings()[0].pValues), VK_FALSE);
  EXPECT_EQ(std::string(settings.settings()[1].pSettingName), "MVK_CONFIG_FAST_MATH_ENABLED");
  EXPECT_EQ(*static_cast<const std::int32_t*>(settings.settings()[1].pValues),
            VulkanInstanceLayerSettings::kMoltenVkFastMathAlways_);
  EXPECT_EQ(std::string(settings.settings()[2].pSettingName),
            "MVK_CONFIG_USE_METAL_ARGUMENT_BUFFERS");
  EXPECT_EQ(*static_cast<const std::int32_t*>(settings.settings()[2].pValues),
            VulkanInstanceLayerSettings::kMoltenVkArgumentBuffersNever_);
  for (const auto& setting : settings.settings()) {
    EXPECT_EQ(setting.valueCount, 1u);
  }
}

TEST(VulkanInstanceLayerSettingsTest, KeepsMetalArgumentBuffersWhenTheyAreUsed) {
  VulkanInstanceExtensionSelection selection;
  selection.set_configures_driver(true);
  const VulkanInstanceLayerSettings settings(
      selection, VulkanInstanceLayerSettingsValues::kUsesMetalArgumentBuffers_);
  ASSERT_EQ(settings.settings().size(), 1u);
  EXPECT_EQ(std::string(settings.settings()[0].pLayerName),
            VulkanInstanceLayerSettings::kMoltenVkLayerName_);
  EXPECT_EQ(settings.settings()[0].type, VK_LAYER_SETTING_TYPE_INT32_EXT);
}

}  // namespace phase::infrastructure::vulkan
