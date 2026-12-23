#include "core/geometry/image/rgb_image_downsample_calculator_with_area_average.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/geometry/image/image_downsample_calculator_with_area_average.h"

namespace phase::core::geometry {

std::shared_ptr<const domain::frame::RgbImage> RgbImageDownsampleCalculatorWithAreaAverage::Run(
    std::shared_ptr<const domain::frame::RgbImage> image, int max_long_side) {
  if (max_long_side < 1 || image == nullptr || !image->IsValid()) {
    return nullptr;
  }
  if (std::max(image->width(), image->height()) <= max_long_side) {
    return image;
  }
  std::shared_ptr<domain::frame::RgbImage> result = std::make_shared<domain::frame::RgbImage>();
  for (std::size_t channel = 0; channel < kChannelCount_; ++channel) {
    const std::shared_ptr<Eigen::MatrixXf> reduced =
        ImageDownsampleCalculatorWithAreaAverage::Run(ChannelOf(*image, channel), max_long_side);
    WriteChannel(*reduced, channel, result.get());
  }
  return result;
}

Eigen::MatrixXf RgbImageDownsampleCalculatorWithAreaAverage::ChannelOf(
    const domain::frame::RgbImage& image, std::size_t channel) {
  const int width = image.width();
  const int height = image.height();
  const std::vector<std::uint8_t>& pixels = image.pixels();
  Eigen::MatrixXf values(height, width);
  for (int row = 0; row < height; ++row) {
    for (int column = 0; column < width; ++column) {
      values(row, column) = static_cast<float>(pixels[PixelIndex(width, row, column) + channel]);
    }
  }
  return values;
}

void RgbImageDownsampleCalculatorWithAreaAverage::WriteChannel(const Eigen::MatrixXf& values,
                                                               std::size_t channel,
                                                               domain::frame::RgbImage* image) {
  const int height = static_cast<int>(values.rows());
  const int width = static_cast<int>(values.cols());
  image->set_height(height);
  image->set_width(width);
  std::vector<std::uint8_t>& pixels = image->pixels();
  pixels.resize(static_cast<std::size_t>(values.size()) * kChannelCount_);
  for (int row = 0; row < height; ++row) {
    for (int column = 0; column < width; ++column) {
      pixels[PixelIndex(width, row, column) + channel] = static_cast<std::uint8_t>(
          std::lround(std::clamp(values(row, column), 0.0f, kMaxCodeValue_)));
    }
  }
}

std::size_t RgbImageDownsampleCalculatorWithAreaAverage::PixelIndex(int width, int row,
                                                                    int column) {
  return (static_cast<std::size_t>(row) * static_cast<std::size_t>(width) +
          static_cast<std::size_t>(column)) *
         kChannelCount_;
}

}  // namespace phase::core::geometry
