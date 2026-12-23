#include "infrastructure/splat/training/splat_raster_passes_with_vulkan.h"

#include <stdexcept>

#include "infrastructure/splat/training/splat_raster_kernels.h"

namespace phase::infrastructure::splat {

SplatRasterPassesWithVulkan::SplatRasterPassesWithVulkan(vulkan::VulkanDevice& device) {
  const VkPhysicalDeviceLimits& limits = device.handles().limits();
  if (limits.maxComputeWorkGroupInvocations < SplatRasterKernels::kParameterWorkgroupSize_ ||
      limits.maxComputeWorkGroupSize[0] < SplatRasterKernels::kParameterWorkgroupSize_ ||
      limits.maxComputeWorkGroupSize[1] < SplatRasterKernels::kImageWorkgroupSize_) {
    throw std::runtime_error("The Vulkan splat rasterizer needs 256-invocation workgroups.");
  }
  resources_ = std::make_unique<SplatRasterResourcesWithVulkan>(device);
  composite_ = std::make_unique<SplatCompositePassWithVulkan>(device, *resources_);
  contribution_ = std::make_unique<SplatContributionPassWithVulkan>(device, *resources_);
  backward_ = std::make_unique<SplatBackwardPassWithVulkan>(device, *resources_);
}

SplatRasterPassesWithVulkan::~SplatRasterPassesWithVulkan() = default;

domain::frame::RenderedImage SplatRasterPassesWithVulkan::Composite(
    SplatPreparationPassWithVulkan& prepared, const domain::splat::RenderSettings& settings) {
  return composite_->Run(prepared, settings);
}

void SplatRasterPassesWithVulkan::CompositeOnDevice(SplatPreparationPassWithVulkan& prepared,
                                                    const domain::splat::RenderSettings& settings) {
  composite_->RunOnDevice(prepared, settings);
}

void SplatRasterPassesWithVulkan::RecordCompositeOnDevice(
    vulkan::VulkanComputeRecording& recording, SplatPreparationPassWithVulkan& prepared,
    const domain::splat::RenderSettings& settings) {
  composite_->RecordOnDevice(recording, prepared, settings);
}

domain::splat::SplatContributions SplatRasterPassesWithVulkan::Contributions(
    SplatPreparationPassWithVulkan& prepared, const domain::splat::RenderSettings& settings,
    Eigen::Index gaussian_count,
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
    const domain::splat::SplatContributionRowData& row_data, std::size_t weight_bytes) {
  return contribution_->Run(prepared, settings, gaussian_count, label_image, row_data,
                            weight_bytes);
}

domain::splat::GaussianSetGradients SplatRasterPassesWithVulkan::BackwardFromDeviceGradient(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings, SplatPreparationPassWithVulkan& prepared,
    const VulkanResidentGaussians& resident) {
  return backward_->Run(gaussians, camera, settings, prepared, resident);
}

void SplatRasterPassesWithVulkan::RecordBackwardOnDevice(
    vulkan::VulkanComputeRecording& recording, const domain::splat::GaussianSet& gaussians,
    const domain::frame::PinholeCamera& camera, const domain::splat::RenderSettings& settings,
    SplatPreparationPassWithVulkan& prepared, const VulkanResidentGaussians& resident) {
  backward_->RecordOnDevice(recording, gaussians, camera, settings, prepared, resident);
}

domain::frame::CameraPoseVector SplatRasterPassesWithVulkan::ReadCameraPose() const {
  return backward_->ReadCameraPose();
}

void SplatRasterPassesWithVulkan::WaitForSubmissions() const {
  resources_->frames().WaitAll();
}

const vulkan::VulkanBuffer& SplatRasterPassesWithVulkan::forward_image() const {
  if (resources_->forward_image() == nullptr) {
    throw std::logic_error("No forward image: composite a frame first.");
  }
  return *resources_->forward_image();
}

const vulkan::VulkanBuffer& SplatRasterPassesWithVulkan::mean_pixels(std::size_t gaussian_count) {
  return resources_->Buffer(SplatRasterResourcesWithVulkan::kMeanPixels,
                            2 * gaussian_count * sizeof(float));
}

const vulkan::VulkanBuffer& SplatRasterPassesWithVulkan::sorted_slots(std::size_t gaussian_count) {
  return resources_->Buffer(SplatRasterResourcesWithVulkan::kSortedSlots,
                            gaussian_count * sizeof(std::int32_t));
}

const vulkan::VulkanBuffer& SplatRasterPassesWithVulkan::DeviceImageGradient(int width,
                                                                             int height) {
  const std::size_t pixel_count =
      static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  return resources_->Buffer(
      SplatRasterResourcesWithVulkan::kImageGradient,
      SplatRasterResourcesWithVulkan::kImagePlanes_ * pixel_count * sizeof(float));
}

void SplatRasterPassesWithVulkan::InvalidateForwardCheckpoints() {
  resources_->set_has_forward_checkpoints(false);
}

void SplatRasterPassesWithVulkan::ReleaseBuffers() {
  resources_->ReleaseAll();
}

vulkan::VulkanFrameRing& SplatRasterPassesWithVulkan::frames() {
  return resources_->frames();
}

vulkan::VulkanStagingRing& SplatRasterPassesWithVulkan::uploads() {
  return resources_->uploads();
}

}  // namespace phase::infrastructure::splat
