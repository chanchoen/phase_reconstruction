#include "infrastructure/vulkan/device/vulkan_device_selection_calculator.h"

namespace phase::infrastructure::vulkan {

VulkanDeviceSelection VulkanDeviceSelectionCalculator::Run(
    const std::vector<VulkanDeviceDescription>& descriptions, const VulkanDeviceOptions& options) {
  if (descriptions.empty()) {
    return Unavailable("The Vulkan runtime reports no devices.");
  }
  if (options.adapter_luid().has_value() || options.device_uuid().has_value()) {
    return SelectRequested(descriptions, options);
  }
  return SelectMostCapable(descriptions);
}

VulkanDeviceSelection VulkanDeviceSelectionCalculator::SelectRequested(
    const std::vector<VulkanDeviceDescription>& descriptions, const VulkanDeviceOptions& options) {
  for (std::size_t index = 0; index < descriptions.size(); ++index) {
    const VulkanDeviceDescription& description = descriptions[index];
    if (!IsRequested(description, options)) {
      continue;
    }
    if (!description.unsuitable_reason().empty()) {
      return Unavailable("The requested Vulkan device " + description.name() +
                         " cannot serve the renderer: " + description.unsuitable_reason() + ".");
    }
    return Selected(index);
  }
  return Unavailable(options.adapter_luid().has_value()
                         ? "No Vulkan device has the requested adapter LUID."
                         : "No Vulkan device has the requested device UUID.");
}

VulkanDeviceSelection VulkanDeviceSelectionCalculator::SelectMostCapable(
    const std::vector<VulkanDeviceDescription>& descriptions) {
  std::optional<std::size_t> best;
  std::string reasons;
  for (std::size_t index = 0; index < descriptions.size(); ++index) {
    const VulkanDeviceDescription& description = descriptions[index];
    if (!description.unsuitable_reason().empty()) {
      reasons += (reasons.empty() ? "" : "; ") + description.name() + ": " +
                 description.unsuitable_reason();
      continue;
    }
    if (!best.has_value() || TypeRank(description.type()) < TypeRank(descriptions[*best].type())) {
      best = index;
    }
  }
  if (!best.has_value()) {
    return Unavailable("No Vulkan device can serve the renderer (" + reasons + ").");
  }
  return Selected(best);
}

bool VulkanDeviceSelectionCalculator::IsRequested(const VulkanDeviceDescription& description,
                                                  const VulkanDeviceOptions& options) {
  if (options.adapter_luid().has_value() && description.adapter_luid() != options.adapter_luid()) {
    return false;
  }
  return !options.device_uuid().has_value() || description.device_uuid() == *options.device_uuid();
}

int VulkanDeviceSelectionCalculator::TypeRank(VulkanDeviceType type) {
  switch (type) {
    case VulkanDeviceType::kDiscreteGpu:
      return 0;
    case VulkanDeviceType::kIntegratedGpu:
      return 1;
    case VulkanDeviceType::kVirtualGpu:
      return 2;
    case VulkanDeviceType::kCpu:
      return 3;
    case VulkanDeviceType::kOther:
      return kOtherDeviceRank_;
  }
  return kOtherDeviceRank_;
}

VulkanDeviceSelection VulkanDeviceSelectionCalculator::Selected(
    const std::optional<std::size_t>& index) {
  VulkanDeviceSelection selection;
  selection.set_index(index);
  return selection;
}

VulkanDeviceSelection VulkanDeviceSelectionCalculator::Unavailable(const std::string& reason) {
  VulkanDeviceSelection selection;
  selection.set_unavailable_reason(reason);
  return selection;
}

const std::optional<std::size_t>& VulkanDeviceSelection::index() const {
  return index_;
}

void VulkanDeviceSelection::set_index(const std::optional<std::size_t>& index) {
  index_ = index;
}

const std::string& VulkanDeviceSelection::unavailable_reason() const {
  return unavailable_reason_;
}

void VulkanDeviceSelection::set_unavailable_reason(const std::string& unavailable_reason) {
  unavailable_reason_ = unavailable_reason;
}

}  // namespace phase::infrastructure::vulkan
