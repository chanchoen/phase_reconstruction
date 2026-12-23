#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_COMPOSITE_PASS_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_COMPOSITE_PASS_WITH_VULKAN_H_

#include <cstddef>

#include "domain/frame/rendered_image.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"
#include "infrastructure/splat/training/splat_raster_resources_with_vulkan.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/render_graph/vulkan_resource_access_converter.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {

class SplatCompositePassWithVulkan {
 public:
  SplatCompositePassWithVulkan(vulkan::VulkanDevice& device,
                               SplatRasterResourcesWithVulkan& resources);
  SplatCompositePassWithVulkan(const SplatCompositePassWithVulkan&) = delete;
  SplatCompositePassWithVulkan& operator=(const SplatCompositePassWithVulkan&) = delete;

  domain::frame::RenderedImage Run(SplatPreparationPassWithVulkan& prepared,
                                   const domain::splat::RenderSettings& settings);
  void RunOnDevice(SplatPreparationPassWithVulkan& prepared,
                   const domain::splat::RenderSettings& settings);
  void RecordOnDevice(vulkan::VulkanComputeRecording& recording,
                      SplatPreparationPassWithVulkan& prepared,
                      const domain::splat::RenderSettings& settings);

 private:
  static constexpr vulkan::VulkanResourceAccess kRead_ = vulkan::VulkanResourceAccess::kComputeRead;
  static constexpr vulkan::VulkanResourceAccess kWrite_ =
      vulkan::VulkanResourceAccess::kComputeWrite;

  void CompositeBands(SplatPreparationPassWithVulkan& prepared,
                      const domain::splat::RenderSettings& settings,
                      const vulkan::VulkanBuffer* readback);
  void RecordCompositeBand(vulkan::VulkanComputeRecording& recording,
                           const VulkanSplatDeviceFrame& frame,
                           const domain::splat::RenderSettings& settings, int band_count,
                           const vulkan::VulkanBuffer& image);
  static domain::frame::RenderedImage ReadImage(const vulkan::VulkanBuffer& readback, int width,
                                                int height);
  static std::size_t ImageBytes(const domain::splat::RenderSettings& settings);

  vulkan::VulkanDevice& device_;
  SplatRasterResourcesWithVulkan& resources_;
  vulkan::VulkanComputeKernel composite_rows_;
  vulkan::VulkanComputeKernel composite_checkpoints_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_COMPOSITE_PASS_WITH_VULKAN_H_
