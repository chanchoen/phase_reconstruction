#include "core/geometry/image/rendered_image_byte_converter.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phase::core::geometry {

domain::frame::RgbImage RenderedImageByteConverter::Run(const domain::frame::RenderedImage& image) {
  const Eigen::MatrixXf& red = image.red();
  const Eigen::MatrixXf& green = image.green();
  const Eigen::MatrixXf& blue = image.blue();
  domain::frame::RgbImage rgb;
  const int width = static_cast<int>(red.cols());
  const int height = static_cast<int>(red.rows());
  rgb.set_width(width);
  rgb.set_height(height);
  std::vector<std::uint8_t>& pixels = rgb.pixels();
  pixels.resize(static_cast<std::size_t>(width) * height * domain::frame::RgbImage::kChannelCount_);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const std::size_t offset =
          (static_cast<std::size_t>(y) * width + x) * domain::frame::RgbImage::kChannelCount_;
      pixels[offset] = ToByte(red(y, x));
      pixels[offset + 1] = ToByte(green(y, x));
      pixels[offset + 2] = ToByte(blue(y, x));
    }
  }
  return rgb;
}

std::uint8_t RenderedImageByteConverter::ToByte(float value) {
  return static_cast<std::uint8_t>(
      std::clamp(std::lround(value * domain::frame::RgbImage::kMaxCodeValue_), 0L,
                 static_cast<long>(domain::frame::RgbImage::kMaxCodeValue_)));
}

}  // namespace phase::core::geometry
