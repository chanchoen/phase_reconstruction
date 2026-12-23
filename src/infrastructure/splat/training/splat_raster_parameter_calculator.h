#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_PARAMETER_CALCULATOR_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_PARAMETER_CALCULATOR_H_

#include <cstddef>
#include <cstdint>

#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_gpu_types.h"
#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"

namespace phase::infrastructure::splat {

class SplatRasterParameterCalculator {
 public:
  static std::uint32_t CalculateGroupCount(std::size_t count, std::uint32_t workgroup);
  static GpuCompositingParameters CalculateCompositingParameters(
      const domain::splat::RenderSettings& settings, const VulkanSplatDeviceFrame& frame);
  static int CalculateBandPixelRows(const VulkanSplatDeviceFrame& frame,
                                    const domain::splat::RenderSettings& settings);
  static void ValidateFrameSize(const VulkanSplatDeviceFrame& frame,
                                const domain::splat::RenderSettings& settings);
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_PARAMETER_CALCULATOR_H_
