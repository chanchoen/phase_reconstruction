#include "infrastructure/splat/training/splat_raster_parameter_calculator.h"

#include <algorithm>
#include <stdexcept>

namespace phase::infrastructure::splat {

std::uint32_t SplatRasterParameterCalculator::CalculateGroupCount(std::size_t count,
                                                                  std::uint32_t workgroup) {
  return static_cast<std::uint32_t>((std::max<std::size_t>(count, 1) + workgroup - 1) / workgroup);
}

GpuCompositingParameters SplatRasterParameterCalculator::CalculateCompositingParameters(
    const domain::splat::RenderSettings& settings, const VulkanSplatDeviceFrame& frame) {
  GpuCompositingParameters parameters{};
  parameters.image_width = settings.image_width();
  parameters.image_height = settings.image_height();
  parameters.splat_count = frame.splat_count();
  parameters.tile_size = frame.tile_size();
  parameters.tile_count_x = frame.tile_count_x();
  parameters.min_alpha = settings.min_alpha();
  parameters.max_alpha = settings.max_alpha();
  parameters.transmittance_epsilon = settings.transmittance_epsilon();
  const Eigen::Vector3f& background_rgb = settings.background_rgb();
  parameters.background_red = background_rgb.x();
  parameters.background_green = background_rgb.y();
  parameters.background_blue = background_rgb.z();
  return parameters;
}

int SplatRasterParameterCalculator::CalculateBandPixelRows(
    const VulkanSplatDeviceFrame& frame, const domain::splat::RenderSettings& settings) {
  return std::min(frame.band_row_end() * frame.tile_size(), settings.image_height()) -
         frame.band_row_begin() * frame.tile_size();
}

void SplatRasterParameterCalculator::ValidateFrameSize(
    const VulkanSplatDeviceFrame& frame, const domain::splat::RenderSettings& settings) {
  if (frame.image_width() != settings.image_width() ||
      frame.image_height() != settings.image_height()) {
    throw std::invalid_argument("The prepared splat frame does not match the render size.");
  }
}

}  // namespace phase::infrastructure::splat
