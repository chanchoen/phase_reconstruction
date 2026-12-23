#include "infrastructure/vulkan/device/vulkan_instance_extension_calculator.h"

#include <algorithm>

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

VulkanInstanceExtensionSelection VulkanInstanceExtensionCalculator::Run(
    const std::vector<std::string>& offered, const std::vector<std::string>& optional,
    const std::optional<std::vector<std::string>>& driver_offered,
    const std::optional<std::vector<std::string>>& validation_layer_offered) {
  VulkanInstanceExtensionSelection selection;
  AppendDriverExtensions(offered, optional, driver_offered, &selection);
  AppendValidationExtensions(offered, validation_layer_offered, &selection);
  return selection;
}

void VulkanInstanceExtensionCalculator::AppendDriverExtensions(
    const std::vector<std::string>& offered, const std::vector<std::string>& optional,
    const std::optional<std::vector<std::string>>& driver_offered,
    VulkanInstanceExtensionSelection* selection) {
  std::vector<std::string>& enabled = selection->enabled();
  selection->set_loads_driver_directly(
      driver_offered.has_value() &&
      Contains(offered, VK_LUNARG_DIRECT_DRIVER_LOADING_EXTENSION_NAME));
  if (selection->loads_driver_directly()) {
    enabled.emplace_back(VK_LUNARG_DIRECT_DRIVER_LOADING_EXTENSION_NAME);
  }
  for (const auto& name : optional) {
    const bool is_offered = Contains(offered, name) ||
                            (selection->loads_driver_directly() && Contains(*driver_offered, name));
    if (is_offered && !Contains(enabled, name)) {
      enabled.push_back(name);
    }
  }
  selection->set_configures_driver(
      Contains(offered, VK_EXT_LAYER_SETTINGS_EXTENSION_NAME) ||
      (selection->loads_driver_directly() &&
       Contains(*driver_offered, VK_EXT_LAYER_SETTINGS_EXTENSION_NAME)));
  if (selection->configures_driver() && !Contains(enabled, VK_EXT_LAYER_SETTINGS_EXTENSION_NAME)) {
    enabled.emplace_back(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME);
  }
}

void VulkanInstanceExtensionCalculator::AppendValidationExtensions(
    const std::vector<std::string>& offered,
    const std::optional<std::vector<std::string>>& validation_layer_offered,
    VulkanInstanceExtensionSelection* selection) {
  if (validation_layer_offered.has_value()) {
    selection->set_uses_validation(
        Contains(offered, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) ||
        Contains(*validation_layer_offered, VK_EXT_DEBUG_UTILS_EXTENSION_NAME));
    selection->set_uses_layer_settings(
        selection->uses_validation() &&
        Contains(*validation_layer_offered, VK_EXT_LAYER_SETTINGS_EXTENSION_NAME));
  }
  if (!selection->uses_validation()) {
    return;
  }
  selection->enabled().emplace_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
  if (selection->uses_layer_settings() && !selection->configures_driver()) {
    selection->enabled().emplace_back(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME);
  }
}

bool VulkanInstanceExtensionCalculator::Contains(const std::vector<std::string>& names,
                                                 const std::string& name) {
  return std::find(names.begin(), names.end(), name) != names.end();
}

const std::vector<std::string>& VulkanInstanceExtensionSelection::enabled() const {
  return enabled_;
}

std::vector<std::string>& VulkanInstanceExtensionSelection::enabled() {
  return enabled_;
}

void VulkanInstanceExtensionSelection::set_enabled(const std::vector<std::string>& enabled) {
  enabled_ = enabled;
}

bool VulkanInstanceExtensionSelection::loads_driver_directly() const {
  return loads_driver_directly_;
}

void VulkanInstanceExtensionSelection::set_loads_driver_directly(bool loads_driver_directly) {
  loads_driver_directly_ = loads_driver_directly;
}

bool VulkanInstanceExtensionSelection::configures_driver() const {
  return configures_driver_;
}

void VulkanInstanceExtensionSelection::set_configures_driver(bool configures_driver) {
  configures_driver_ = configures_driver;
}

bool VulkanInstanceExtensionSelection::uses_validation() const {
  return uses_validation_;
}

void VulkanInstanceExtensionSelection::set_uses_validation(bool uses_validation) {
  uses_validation_ = uses_validation;
}

bool VulkanInstanceExtensionSelection::uses_layer_settings() const {
  return uses_layer_settings_;
}

void VulkanInstanceExtensionSelection::set_uses_layer_settings(bool uses_layer_settings) {
  uses_layer_settings_ = uses_layer_settings;
}

}  // namespace phase::infrastructure::vulkan
