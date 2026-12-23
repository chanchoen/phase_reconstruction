#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_VULKAN_RESIDENT_GAUSSIANS_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_VULKAN_RESIDENT_GAUSSIANS_H_

#include <cstddef>

#include "infrastructure/vulkan/memory/vulkan_buffer.h"

namespace phase::infrastructure::splat {
class VulkanResidentGaussians {
 public:
  static constexpr std::size_t kPositionColumn_ = 0;
  static constexpr std::size_t kLogScaleColumn_ = 3;
  static constexpr std::size_t kRotationColumn_ = 6;
  static constexpr std::size_t kLogitOpacityColumn_ = 10;
  static constexpr std::size_t kGeometryColumns_ = 11;
  static constexpr std::size_t kViewDirectionColumn_ = 14;
  static constexpr std::size_t kViewDirectionColumnCount_ = 3;

  static std::size_t CalculateGradientByteCount(std::size_t parameter_column_count,
                                                std::size_t row_count);

  vulkan::VulkanBuffer* parameters() const;
  void set_parameters(vulkan::VulkanBuffer* parameters);
  vulkan::VulkanBuffer* gradients() const;
  void set_gradients(vulkan::VulkanBuffer* gradients);
  vulkan::VulkanBuffer* densify() const;
  void set_densify(vulkan::VulkanBuffer* densify);
  int count() const;
  void set_count(int count);
  int sh_degree() const;
  void set_sh_degree(int sh_degree);
  int sh_column_count() const;
  void set_sh_column_count(int sh_column_count);

 private:
  vulkan::VulkanBuffer* parameters_ = nullptr;
  vulkan::VulkanBuffer* gradients_ = nullptr;
  vulkan::VulkanBuffer* densify_ = nullptr;
  int count_ = 0;
  int sh_degree_ = 0;
  int sh_column_count_ = 0;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_VULKAN_RESIDENT_GAUSSIANS_H_
