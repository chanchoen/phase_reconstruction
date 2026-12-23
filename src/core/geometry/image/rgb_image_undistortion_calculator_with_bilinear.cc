#include "core/geometry/image/rgb_image_undistortion_calculator_with_bilinear.h"

#include "core/geometry/image/image_remap_calculator_with_bilinear.h"
#include "core/geometry/image/rendered_image_byte_converter.h"
#include "core/geometry/image/rendered_image_downsample_calculator_with_area_average.h"
#include "domain/frame/rendered_image.h"

namespace phase::core::geometry {

std::shared_ptr<domain::frame::RgbImage> RgbImageUndistortionCalculatorWithBilinear::Run(
    const domain::frame::RgbImage& image, const UndistortionMap& map, int max_long_side) {
  std::shared_ptr<domain::frame::RenderedImage> resampled =
      ImageRemapCalculatorWithBilinear::Run(image, map);
  if (resampled != nullptr && max_long_side > 0) {
    resampled = RenderedImageDownsampleCalculatorWithAreaAverage::Run(*resampled, max_long_side);
  }
  if (resampled == nullptr) {
    return nullptr;
  }
  return std::make_shared<domain::frame::RgbImage>(RenderedImageByteConverter::Run(*resampled));
}

}  // namespace phase::core::geometry
