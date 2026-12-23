#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_INSTANCE_EXTENSION_CALCULATOR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_INSTANCE_EXTENSION_CALCULATOR_H_

#include <optional>
#include <string>
#include <vector>

namespace phase::infrastructure::vulkan {

class VulkanInstanceExtensionSelection {
 public:
  const std::vector<std::string>& enabled() const;
  std::vector<std::string>& enabled();
  void set_enabled(const std::vector<std::string>& enabled);
  bool loads_driver_directly() const;
  void set_loads_driver_directly(bool loads_driver_directly);
  bool configures_driver() const;
  void set_configures_driver(bool configures_driver);
  bool uses_validation() const;
  void set_uses_validation(bool uses_validation);
  bool uses_layer_settings() const;
  void set_uses_layer_settings(bool uses_layer_settings);

 private:
  std::vector<std::string> enabled_;
  bool loads_driver_directly_ = false;
  bool configures_driver_ = false;
  bool uses_validation_ = false;
  bool uses_layer_settings_ = false;
};

class VulkanInstanceExtensionCalculator {
 public:
  static VulkanInstanceExtensionSelection Run(
      const std::vector<std::string>& offered, const std::vector<std::string>& optional,
      const std::optional<std::vector<std::string>>& driver_offered,
      const std::optional<std::vector<std::string>>& validation_layer_offered);

 private:
  static void AppendDriverExtensions(const std::vector<std::string>& offered,
                                     const std::vector<std::string>& optional,
                                     const std::optional<std::vector<std::string>>& driver_offered,
                                     VulkanInstanceExtensionSelection* selection);
  static void AppendValidationExtensions(
      const std::vector<std::string>& offered,
      const std::optional<std::vector<std::string>>& validation_layer_offered,
      VulkanInstanceExtensionSelection* selection);
  static bool Contains(const std::vector<std::string>& names, const std::string& name);
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_INSTANCE_EXTENSION_CALCULATOR_H_
