#include "infrastructure/vulkan/device/vulkan_instance_extension_calculator.h"

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

TEST(VulkanInstanceExtensionCalculatorTest, EnablesOnlyOfferedOptionalExtensionsOnce) {
  const std::vector<std::string> offered = {"VK_KHR_surface", "VK_EXT_metal_surface"};
  const VulkanInstanceExtensionSelection selection = VulkanInstanceExtensionCalculator::Run(
      offered, {"VK_KHR_surface", "VK_KHR_win32_surface", "VK_KHR_surface"}, std::nullopt,
      std::nullopt);
  EXPECT_EQ(selection.enabled(), std::vector<std::string>{"VK_KHR_surface"});
  EXPECT_FALSE(selection.loads_driver_directly());
  EXPECT_FALSE(selection.configures_driver());
  EXPECT_FALSE(selection.uses_validation());
  EXPECT_FALSE(selection.uses_layer_settings());
}

TEST(VulkanInstanceExtensionCalculatorTest, PutsLayerSettingsAfterOptionalWhenTheDriverTakesThem) {
  const std::vector<std::string> offered = {VK_EXT_LAYER_SETTINGS_EXTENSION_NAME, "VK_KHR_surface"};
  const VulkanInstanceExtensionSelection selection = VulkanInstanceExtensionCalculator::Run(
      offered, {"VK_KHR_surface"}, std::nullopt, std::nullopt);
  const std::vector<std::string> expected = {"VK_KHR_surface",
                                             VK_EXT_LAYER_SETTINGS_EXTENSION_NAME};
  EXPECT_EQ(selection.enabled(), expected);
  EXPECT_TRUE(selection.configures_driver());
}

TEST(VulkanInstanceExtensionCalculatorTest, ConfiguresADirectlyLoadedDriverThatTakesLayerSettings) {
  const VulkanInstanceExtensionSelection selection = VulkanInstanceExtensionCalculator::Run(
      {VK_LUNARG_DIRECT_DRIVER_LOADING_EXTENSION_NAME}, {},
      std::vector<std::string>{VK_EXT_LAYER_SETTINGS_EXTENSION_NAME}, std::nullopt);
  const std::vector<std::string> expected = {VK_LUNARG_DIRECT_DRIVER_LOADING_EXTENSION_NAME,
                                             VK_EXT_LAYER_SETTINGS_EXTENSION_NAME};
  EXPECT_EQ(selection.enabled(), expected);
  EXPECT_TRUE(selection.configures_driver());
}

TEST(VulkanInstanceExtensionCalculatorTest, PutsDirectDriverLoadingFirstWhenADriverIsGiven) {
  const std::vector<std::string> offered = {"VK_KHR_surface",
                                            VK_LUNARG_DIRECT_DRIVER_LOADING_EXTENSION_NAME};
  const VulkanInstanceExtensionSelection selection = VulkanInstanceExtensionCalculator::Run(
      offered, {"VK_KHR_surface"}, std::vector<std::string>{}, std::nullopt);
  const std::vector<std::string> expected = {VK_LUNARG_DIRECT_DRIVER_LOADING_EXTENSION_NAME,
                                             "VK_KHR_surface"};
  EXPECT_EQ(selection.enabled(), expected);
  EXPECT_TRUE(selection.loads_driver_directly());
}

TEST(VulkanInstanceExtensionCalculatorTest, LoadsADriverDirectlyOnlyWhenTheLoaderOffersIt) {
  const VulkanInstanceExtensionSelection without_driver = VulkanInstanceExtensionCalculator::Run(
      {VK_LUNARG_DIRECT_DRIVER_LOADING_EXTENSION_NAME}, {}, std::nullopt, std::nullopt);
  EXPECT_FALSE(without_driver.loads_driver_directly());
  EXPECT_TRUE(without_driver.enabled().empty());

  const VulkanInstanceExtensionSelection not_offered = VulkanInstanceExtensionCalculator::Run(
      {"VK_KHR_surface"}, {}, std::vector<std::string>{}, std::nullopt);
  EXPECT_FALSE(not_offered.loads_driver_directly());
  EXPECT_TRUE(not_offered.enabled().empty());
}

TEST(VulkanInstanceExtensionCalculatorTest,
     EnablesTheDriversOwnExtensionsOnlyWhenLoadingItDirectly) {
  const std::vector<std::string> driver_offered = {"VK_KHR_surface", "VK_EXT_metal_surface"};
  const VulkanInstanceExtensionSelection direct = VulkanInstanceExtensionCalculator::Run(
      {VK_LUNARG_DIRECT_DRIVER_LOADING_EXTENSION_NAME},
      {"VK_KHR_surface", "VK_EXT_metal_surface", "VK_KHR_win32_surface"}, driver_offered,
      std::nullopt);
  const std::vector<std::string> expected = {VK_LUNARG_DIRECT_DRIVER_LOADING_EXTENSION_NAME,
                                             "VK_KHR_surface", "VK_EXT_metal_surface"};
  EXPECT_EQ(direct.enabled(), expected);

  const VulkanInstanceExtensionSelection no_direct_loading =
      VulkanInstanceExtensionCalculator::Run({}, {"VK_KHR_surface"}, driver_offered, std::nullopt);
  EXPECT_FALSE(no_direct_loading.loads_driver_directly());
  EXPECT_TRUE(no_direct_loading.enabled().empty());
}

TEST(VulkanInstanceExtensionCalculatorTest, ValidatesOnlyWhenDebugUtilsIsOffered) {
  const VulkanInstanceExtensionSelection without_debug_utils =
      VulkanInstanceExtensionCalculator::Run({}, {}, std::nullopt, std::vector<std::string>{});
  EXPECT_FALSE(without_debug_utils.uses_validation());
  EXPECT_TRUE(without_debug_utils.enabled().empty());

  const VulkanInstanceExtensionSelection with_layer_debug_utils =
      VulkanInstanceExtensionCalculator::Run(
          {}, {}, std::nullopt,
          std::vector<std::string>{VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
                                   VK_EXT_LAYER_SETTINGS_EXTENSION_NAME});
  EXPECT_TRUE(with_layer_debug_utils.uses_validation());
  EXPECT_TRUE(with_layer_debug_utils.uses_layer_settings());
  const std::vector<std::string> expected = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
                                             VK_EXT_LAYER_SETTINGS_EXTENSION_NAME};
  EXPECT_EQ(with_layer_debug_utils.enabled(), expected);
}

TEST(VulkanInstanceExtensionCalculatorTest, DoesNotRepeatLayerSettingsTheDriverAlreadyEnables) {
  const std::vector<std::string> offered = {VK_EXT_LAYER_SETTINGS_EXTENSION_NAME,
                                            VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
  const VulkanInstanceExtensionSelection selection = VulkanInstanceExtensionCalculator::Run(
      offered, {}, std::nullopt, std::vector<std::string>{VK_EXT_LAYER_SETTINGS_EXTENSION_NAME});
  const std::vector<std::string> expected = {VK_EXT_LAYER_SETTINGS_EXTENSION_NAME,
                                             VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
  EXPECT_EQ(selection.enabled(), expected);
  EXPECT_TRUE(selection.uses_validation());
  EXPECT_TRUE(selection.uses_layer_settings());
  EXPECT_TRUE(selection.configures_driver());
}

}  // namespace phase::infrastructure::vulkan
