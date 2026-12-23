#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_SELECTION_CALCULATOR_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_SELECTION_CALCULATOR_H_

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "infrastructure/vulkan/device/vulkan_device_context.h"

namespace phase::infrastructure::vulkan {

class VulkanDeviceSelection {
 public:
  const std::optional<std::size_t>& index() const;
  void set_index(const std::optional<std::size_t>& index);
  const std::string& unavailable_reason() const;
  void set_unavailable_reason(const std::string& unavailable_reason);

 private:
  std::optional<std::size_t> index_;
  std::string unavailable_reason_;
};

class VulkanDeviceSelectionCalculator {
 public:
  static VulkanDeviceSelection Run(const std::vector<VulkanDeviceDescription>& descriptions,
                                   const VulkanDeviceOptions& options);
  static int TypeRank(VulkanDeviceType type);

 private:
  static VulkanDeviceSelection SelectRequested(
      const std::vector<VulkanDeviceDescription>& descriptions, const VulkanDeviceOptions& options);
  static VulkanDeviceSelection SelectMostCapable(
      const std::vector<VulkanDeviceDescription>& descriptions);
  static bool IsRequested(const VulkanDeviceDescription& description,
                          const VulkanDeviceOptions& options);
  static VulkanDeviceSelection Selected(const std::optional<std::size_t>& index);
  static VulkanDeviceSelection Unavailable(const std::string& reason);
  static constexpr int kOtherDeviceRank_ = 4;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_SELECTION_CALCULATOR_H_
