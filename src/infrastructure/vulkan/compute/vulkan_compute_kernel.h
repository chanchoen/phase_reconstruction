#ifndef INFRASTRUCTURE_VULKAN_COMPUTE_VULKAN_COMPUTE_KERNEL_H_
#define INFRASTRUCTURE_VULKAN_COMPUTE_VULKAN_COMPUTE_KERNEL_H_

#include <cstdint>
#include <string>
#include <vector>

#include "wrapped_external/vulkan_include.h"

#include "infrastructure/vulkan/pipeline/vulkan_compute_pipeline.h"
#include "infrastructure/vulkan/pipeline/vulkan_pipeline_layout.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::vulkan {

class VulkanComputeKernelDescription {
 public:
  VulkanComputeKernelDescription() = default;
  VulkanComputeKernelDescription(const std::string& name, const VulkanSpirv& spirv,
                                 const std::vector<std::uint32_t>& buffer_bindings,
                                 std::uint32_t push_constant_bytes,
                                 const std::vector<std::uint32_t>& specialization_constants = {},
                                 std::uint32_t required_subgroup_size = 0);
  const std::string& name() const;
  void set_name(const std::string& name);
  const VulkanSpirv& spirv() const;
  void set_spirv(const VulkanSpirv& spirv);
  const std::vector<std::uint32_t>& buffer_bindings() const;
  void set_buffer_bindings(const std::vector<std::uint32_t>& buffer_bindings);
  std::uint32_t push_constant_bytes() const;
  void set_push_constant_bytes(std::uint32_t push_constant_bytes);
  const std::vector<std::uint32_t>& specialization_constants() const;
  void set_specialization_constants(const std::vector<std::uint32_t>& specialization_constants);
  std::uint32_t required_subgroup_size() const;
  void set_required_subgroup_size(std::uint32_t required_subgroup_size);

 private:
  std::string name_;
  VulkanSpirv spirv_;
  std::vector<std::uint32_t> buffer_bindings_;
  std::uint32_t push_constant_bytes_ = 0;
  std::vector<std::uint32_t> specialization_constants_;
  std::uint32_t required_subgroup_size_ = 0;
};

class VulkanComputeKernel {
 public:
  VulkanComputeKernel(VulkanDevice& device, const VulkanComputeKernelDescription& description);
  VulkanComputeKernel(const VulkanComputeKernel&) = delete;
  VulkanComputeKernel& operator=(const VulkanComputeKernel&) = delete;

  const std::string& name() const;
  const VulkanPipelineLayout& layout() const;
  const VulkanComputePipeline& pipeline() const;
  std::size_t storage_buffer_count() const;
  std::uint32_t buffer_binding(std::size_t index) const;

 private:
  std::string name_;
  std::vector<std::uint32_t> buffer_bindings_;
  VulkanPipelineLayout layout_;
  VulkanComputePipeline pipeline_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_COMPUTE_VULKAN_COMPUTE_KERNEL_H_
