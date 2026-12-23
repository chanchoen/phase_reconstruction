#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_PASSES_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_PASSES_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <memory>

#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/render_settings.h"
#include "domain/splat/splat_contribution_row_data.h"
#include "domain/splat/splat_contributions.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/splat/training/splat_backward_pass_with_vulkan.h"
#include "infrastructure/splat/training/splat_composite_pass_with_vulkan.h"
#include "infrastructure/splat/training/splat_contribution_pass_with_vulkan.h"
#include "infrastructure/splat/training/splat_raster_resources_with_vulkan.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {
class SplatRasterPassesWithVulkan {
 public:
  explicit SplatRasterPassesWithVulkan(vulkan::VulkanDevice& device);
  ~SplatRasterPassesWithVulkan();
  SplatRasterPassesWithVulkan(const SplatRasterPassesWithVulkan&) = delete;
  SplatRasterPassesWithVulkan& operator=(const SplatRasterPassesWithVulkan&) = delete;

  domain::frame::RenderedImage Composite(SplatPreparationPassWithVulkan& prepared,
                                         const domain::splat::RenderSettings& settings);
  void CompositeOnDevice(SplatPreparationPassWithVulkan& prepared,
                         const domain::splat::RenderSettings& settings);
  void RecordCompositeOnDevice(vulkan::VulkanComputeRecording& recording,
                               SplatPreparationPassWithVulkan& prepared,
                               const domain::splat::RenderSettings& settings);

  domain::splat::SplatContributions Contributions(
      SplatPreparationPassWithVulkan& prepared, const domain::splat::RenderSettings& settings,
      Eigen::Index gaussian_count,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data, std::size_t weight_bytes);

  domain::splat::GaussianSetGradients BackwardFromDeviceGradient(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings, SplatPreparationPassWithVulkan& prepared,
      const VulkanResidentGaussians& resident);
  void RecordBackwardOnDevice(vulkan::VulkanComputeRecording& recording,
                              const domain::splat::GaussianSet& gaussians,
                              const domain::frame::PinholeCamera& camera,
                              const domain::splat::RenderSettings& settings,
                              SplatPreparationPassWithVulkan& prepared,
                              const VulkanResidentGaussians& resident);
  domain::frame::CameraPoseVector ReadCameraPose() const;

  vulkan::VulkanFrameRing& frames();
  vulkan::VulkanStagingRing& uploads();
  void WaitForSubmissions() const;

  const vulkan::VulkanBuffer& forward_image() const;
  const vulkan::VulkanBuffer& mean_pixels(std::size_t gaussian_count);
  const vulkan::VulkanBuffer& sorted_slots(std::size_t gaussian_count);
  const vulkan::VulkanBuffer& DeviceImageGradient(int width, int height);

  void InvalidateForwardCheckpoints();
  void ReleaseBuffers();

 private:
  std::unique_ptr<SplatCompositePassWithVulkan> composite_;
  std::unique_ptr<SplatContributionPassWithVulkan> contribution_;
  std::unique_ptr<SplatBackwardPassWithVulkan> backward_;
  std::unique_ptr<SplatRasterResourcesWithVulkan> resources_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_PASSES_WITH_VULKAN_H_
