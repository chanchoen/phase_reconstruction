#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PROJECTION_PASS_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PROJECTION_PASS_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "infrastructure/splat/preparation/splat_entity_gpu_types.h"
#include "infrastructure/splat/preparation/splat_preparation_kernels.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_projection_parameter_calculator.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/render_graph/vulkan_resource_access_converter.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {
class SplatProjectionRequest {
 public:
  const VulkanPreprocessingParameters& parameters() const;
  VulkanPreprocessingParameters& parameters();
  void set_parameters(const VulkanPreprocessingParameters& parameters);
  std::size_t gaussian_count() const;
  void set_gaussian_count(std::size_t gaussian_count);
  std::size_t group_count() const;
  void set_group_count(std::size_t group_count);
  const vulkan::VulkanBuffer* external_gaussians() const;
  void set_external_gaussians(const vulkan::VulkanBuffer* external_gaussians);
  const vulkan::VulkanBuffer* smoothing() const;
  void set_smoothing(const vulkan::VulkanBuffer* smoothing);
  std::size_t gaussian_bytes() const;
  void set_gaussian_bytes(std::size_t gaussian_bytes);
  const std::vector<std::uint32_t>* drawn_pages() const;
  void set_drawn_pages(const std::vector<std::uint32_t>* drawn_pages);
  const std::vector<float>* drawn_page_fades() const;
  void set_drawn_page_fades(const std::vector<float>* drawn_page_fades);
  const vulkan::VulkanBuffer* row_entities() const;
  void set_row_entities(const vulkan::VulkanBuffer* row_entities);
  const std::vector<GpuSplatEntity>* entities() const;
  void set_entities(const std::vector<GpuSplatEntity>* entities);

 private:
  VulkanPreprocessingParameters parameters_{};
  std::size_t gaussian_count_ = 0;
  std::size_t group_count_ = 0;
  const vulkan::VulkanBuffer* external_gaussians_ = nullptr;
  const vulkan::VulkanBuffer* smoothing_ = nullptr;
  std::size_t gaussian_bytes_ = 0;
  const std::vector<std::uint32_t>* drawn_pages_ = nullptr;
  const std::vector<float>* drawn_page_fades_ = nullptr;
  const vulkan::VulkanBuffer* row_entities_ = nullptr;
  const std::vector<GpuSplatEntity>* entities_ = nullptr;
};

class SplatProjectionPassWithVulkan {
 public:
  explicit SplatProjectionPassWithVulkan(vulkan::VulkanDevice& device);
  SplatProjectionPassWithVulkan(const SplatProjectionPassWithVulkan&) = delete;
  SplatProjectionPassWithVulkan& operator=(const SplatProjectionPassWithVulkan&) = delete;

  void Record(vulkan::VulkanComputeRecording& recording,
              SplatPreparationResourcesWithVulkan& resources, const SplatProjectionRequest& request,
              const vulkan::VulkanBuffer& device_counts);

 private:
  struct Outputs {
    const vulkan::VulkanBuffer* projected = nullptr;
    const vulkan::VulkanBuffer* depths = nullptr;
    const vulkan::VulkanBuffer* compensations = nullptr;
    const vulkan::VulkanBuffer* tile_counts = nullptr;
    const vulkan::VulkanBuffer* visible_offsets = nullptr;
    vulkan::VulkanBuffer* block_sums = nullptr;
    vulkan::VulkanBuffer* parameters = nullptr;
    vulkan::VulkanBuffer* drawn_pages = nullptr;
    vulkan::VulkanBuffer* drawn_page_fades = nullptr;
    vulkan::VulkanBuffer* entities = nullptr;
  };

  static constexpr vulkan::VulkanResourceAccess kRead_ = vulkan::VulkanResourceAccess::kComputeRead;
  static constexpr vulkan::VulkanResourceAccess kWrite_ =
      vulkan::VulkanResourceAccess::kComputeWrite;
  static constexpr std::size_t kBlockSumsPerGroup_ = 2;

  static Outputs AcquireOutputs(SplatPreparationResourcesWithVulkan& resources,
                                const SplatProjectionRequest& request);
  static const vulkan::VulkanBuffer& AcquireGaussians(
      SplatPreparationResourcesWithVulkan& resources, const SplatProjectionRequest& request);
  void RecordProjection(vulkan::VulkanComputeRecording& recording,
                        SplatPreparationResourcesWithVulkan& resources,
                        const SplatProjectionRequest& request, const Outputs& outputs);
  void RecordDeviceCounts(vulkan::VulkanComputeRecording& recording,
                          const SplatProjectionRequest& request, const Outputs& outputs,
                          const vulkan::VulkanBuffer& device_counts);

  vulkan::VulkanDevice& device_;
  vulkan::VulkanComputeKernel project_;
  vulkan::VulkanComputeKernel count_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PROJECTION_PASS_WITH_VULKAN_H_
