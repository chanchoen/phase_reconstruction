#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"

#include <algorithm>

namespace phase::infrastructure::splat {

std::size_t VulkanResidentGaussians::CalculateGradientByteCount(std::size_t parameter_column_count,
                                                                std::size_t row_count) {
  const std::size_t column_count =
      std::max(parameter_column_count, kViewDirectionColumn_ + kViewDirectionColumnCount_);
  return column_count * row_count * sizeof(float);
}

vulkan::VulkanBuffer* VulkanResidentGaussians::parameters() const {
  return parameters_;
}

void VulkanResidentGaussians::set_parameters(vulkan::VulkanBuffer* parameters) {
  parameters_ = parameters;
}

vulkan::VulkanBuffer* VulkanResidentGaussians::gradients() const {
  return gradients_;
}

void VulkanResidentGaussians::set_gradients(vulkan::VulkanBuffer* gradients) {
  gradients_ = gradients;
}

vulkan::VulkanBuffer* VulkanResidentGaussians::densify() const {
  return densify_;
}

void VulkanResidentGaussians::set_densify(vulkan::VulkanBuffer* densify) {
  densify_ = densify;
}

int VulkanResidentGaussians::count() const {
  return count_;
}

void VulkanResidentGaussians::set_count(int count) {
  count_ = count;
}

int VulkanResidentGaussians::sh_degree() const {
  return sh_degree_;
}

void VulkanResidentGaussians::set_sh_degree(int sh_degree) {
  sh_degree_ = sh_degree;
}

int VulkanResidentGaussians::sh_column_count() const {
  return sh_column_count_;
}

void VulkanResidentGaussians::set_sh_column_count(int sh_column_count) {
  sh_column_count_ = sh_column_count;
}

}  // namespace phase::infrastructure::splat
