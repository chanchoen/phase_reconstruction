#include "core/geometry/image/gray_image_calculator.h"

#include <cstddef>
#include <cstdint>

namespace phase::core::geometry {

std::vector<float> GrayImageCalculator::Run(const domain::frame::RgbImage& image) {
  const std::vector<std::uint8_t>& pixels = image.pixels();
  const std::size_t pixel_count =
      static_cast<std::size_t>(image.width()) * static_cast<std::size_t>(image.height());
  std::vector<float> gray(pixel_count);
  for (std::size_t pixel = 0; pixel < pixel_count; ++pixel) {
    const std::size_t offset = pixel * domain::frame::RgbImage::kChannelCount_;
    gray[pixel] = kRedWeight_ * static_cast<float>(pixels[offset]) +
                  kGreenWeight_ * static_cast<float>(pixels[offset + 1]) +
                  kBlueWeight_ * static_cast<float>(pixels[offset + 2]);
  }
  return gray;
}

}  // namespace phase::core::geometry
