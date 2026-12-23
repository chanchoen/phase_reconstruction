#include "infrastructure/splat/training/splat_composite_pass_with_vulkan.h"

#include <cstdint>
#include <stdexcept>

#include "infrastructure/splat/training/splat_raster_kernels.h"
#include "infrastructure/splat/training/splat_raster_parameter_calculator.h"

namespace phase::infrastructure::splat {

SplatCompositePassWithVulkan::SplatCompositePassWithVulkan(
    vulkan::VulkanDevice& device, SplatRasterResourcesWithVulkan& resources)
    : device_(device),
      resources_(resources),
      composite_rows_(device, SplatRasterKernels::Description(
                                  "composite_splats_per_tile_rows",
                                  SplatRasterKernels::CompositeSplatsPerTileRows(), {0, 2, 3, 4},
                                  sizeof(VulkanCompositingRowsPushConstants),
                                  {SplatRasterKernels::kImageWorkgroupSize_,
                                   SplatRasterKernels::kImageWorkgroupSize_})),
      composite_checkpoints_(
          device, SplatRasterKernels::Description(
                      "composite_splats_with_backward_checkpoints",
                      SplatRasterKernels::CompositeSplatsWithBackwardCheckpoints(),
                      {0, 2, 3, 4, 5, 6, 7}, sizeof(VulkanCompositingRowsPushConstants), {})) {}

domain::frame::RenderedImage SplatCompositePassWithVulkan::Run(
    SplatPreparationPassWithVulkan& prepared, const domain::splat::RenderSettings& settings) {
  const std::size_t image_bytes = ImageBytes(settings);
  const vulkan::VulkanBuffer& image =
      resources_.Buffer(SplatRasterResourcesWithVulkan::kImage, image_bytes);
  const vulkan::VulkanBuffer& readable =
      image.is_host_readable()
          ? image
          : resources_.Buffer(SplatRasterResourcesWithVulkan::kImageReadback, image_bytes);
  CompositeBands(prepared, settings, &readable);
  return ReadImage(readable, settings.image_width(), settings.image_height());
}

void SplatCompositePassWithVulkan::RunOnDevice(SplatPreparationPassWithVulkan& prepared,
                                               const domain::splat::RenderSettings& settings) {
  CompositeBands(prepared, settings, nullptr);
}

void SplatCompositePassWithVulkan::RecordOnDevice(vulkan::VulkanComputeRecording& recording,
                                                  SplatPreparationPassWithVulkan& prepared,
                                                  const domain::splat::RenderSettings& settings) {
  const VulkanSplatDeviceFrame& frame = prepared.device_frame();
  SplatRasterParameterCalculator::ValidateFrameSize(frame, settings);
  if (prepared.band_count() != 1 || frame.tile_offsets() == nullptr ||
      frame.tile_splats() == nullptr) {
    throw std::logic_error("Only a single-band frame with tile lists records its composite.");
  }
  const vulkan::VulkanBuffer& image =
      resources_.Buffer(SplatRasterResourcesWithVulkan::kImage, ImageBytes(settings));
  resources_.set_has_forward_checkpoints(false);
  RecordCompositeBand(recording, frame, settings, 1, image);
  resources_.set_forward_image(&image);
}

void SplatCompositePassWithVulkan::CompositeBands(SplatPreparationPassWithVulkan& prepared,
                                                  const domain::splat::RenderSettings& settings,
                                                  const vulkan::VulkanBuffer* readback) {
  SplatRasterParameterCalculator::ValidateFrameSize(prepared.device_frame(), settings);
  const std::size_t image_bytes = ImageBytes(settings);
  const vulkan::VulkanBuffer& image =
      resources_.Buffer(SplatRasterResourcesWithVulkan::kImage, image_bytes);
  const int band_count = prepared.band_count();
  resources_.set_has_forward_checkpoints(false);
  for (int band = 0; band < band_count; ++band) {
    prepared.BinBand(band);
    const VulkanSplatDeviceFrame& frame = prepared.device_frame();
    if (frame.tile_offsets() == nullptr || frame.tile_splats() == nullptr) {
      throw std::runtime_error("The prepared splat frame has no tile lists.");
    }
    vulkan::VulkanComputeRecording recording(device_, resources_.frames(), resources_.uploads());
    RecordCompositeBand(recording, frame, settings, band_count, image);
    if (band + 1 == band_count && readback != nullptr) {
      recording.PrepareHostRead(image, *readback, image_bytes);
    }
    recording.SubmitAndWait();
  }
  resources_.set_forward_image(&image);
}

void SplatCompositePassWithVulkan::RecordCompositeBand(
    vulkan::VulkanComputeRecording& recording, const VulkanSplatDeviceFrame& frame,
    const domain::splat::RenderSettings& settings, int band_count,
    const vulkan::VulkanBuffer& image) {
  const int pixel_rows = SplatRasterParameterCalculator::CalculateBandPixelRows(frame, settings);
  if (pixel_rows <= 0) {
    return;
  }
  VulkanCompositingRowsPushConstants constants{};
  constants.parameters =
      SplatRasterParameterCalculator::CalculateCompositingParameters(settings, frame);
  constants.tile_row_begin = frame.band_row_begin();
  constants.tile_row_end = frame.band_row_end();
  const std::uint32_t groups_x = SplatRasterParameterCalculator::CalculateGroupCount(
      static_cast<std::size_t>(settings.image_width()), SplatRasterKernels::kImageWorkgroupSize_);
  const std::uint32_t groups_y = SplatRasterParameterCalculator::CalculateGroupCount(
      static_cast<std::size_t>(pixel_rows), SplatRasterKernels::kImageWorkgroupSize_);
  const bool writes_checkpoints =
      band_count == 1 && frame.tile_size() == SplatRasterKernels::kBackwardTileSize_;
  if (!writes_checkpoints) {
    recording.Dispatch(composite_rows_,
                       {{frame.sorted_splats(), kRead_},
                        {&image, kWrite_},
                        {frame.tile_offsets(), kRead_},
                        {frame.tile_splats(), kRead_}},
                       &constants, sizeof(constants), groups_x, groups_y);
    return;
  }
  const SplatRasterCheckpointBuffers checkpoint_buffers =
      resources_.AcquireCheckpointBuffers(frame);
  recording.Dispatch(composite_checkpoints_,
                     {{frame.sorted_splats(), kRead_},
                      {&image, kWrite_},
                      {frame.tile_offsets(), kRead_},
                      {frame.tile_splats(), kRead_},
                      {checkpoint_buffers.checkpoints(), kWrite_},
                      {checkpoint_buffers.pixel_finals(), kWrite_},
                      {checkpoint_buffers.pixel_lasts(), kWrite_}},
                     &constants, sizeof(constants), groups_x, groups_y);
  resources_.set_has_forward_checkpoints(true);
}

domain::frame::RenderedImage SplatCompositePassWithVulkan::ReadImage(
    const vulkan::VulkanBuffer& readback, int width, int height) {
  constexpr std::size_t kImagePlanes = SplatRasterResourcesWithVulkan::kImagePlanes_;
  const std::size_t plane_bytes =
      static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * sizeof(float);
  domain::frame::RenderedImage result;
  Eigen::MatrixXf* planes[kImagePlanes] = {&result.red(), &result.green(), &result.blue(),
                                           &result.alpha()};
  for (std::size_t channel = 0; channel < kImagePlanes; ++channel) {
    planes[channel]->resize(height, width);
    readback.Read(planes[channel]->data(), plane_bytes, channel * plane_bytes);
  }
  return result;
}

std::size_t SplatCompositePassWithVulkan::ImageBytes(
    const domain::splat::RenderSettings& settings) {
  return SplatRasterResourcesWithVulkan::kImagePlanes_ *
         static_cast<std::size_t>(settings.image_width()) *
         static_cast<std::size_t>(settings.image_height()) * sizeof(float);
}

}  // namespace phase::infrastructure::splat
