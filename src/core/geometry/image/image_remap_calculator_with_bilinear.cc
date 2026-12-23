#include "core/geometry/image/image_remap_calculator_with_bilinear.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace phase::core::geometry {

std::shared_ptr<domain::frame::RenderedImage> ImageRemapCalculatorWithBilinear::Run(
    const domain::frame::RgbImage& source, const UndistortionMap& map) {
  if (!IsValidInput(source, map)) {
    return nullptr;
  }
  const int map_width = map.width();
  const int map_height = map.height();
  std::shared_ptr<domain::frame::RenderedImage> result = CreateImage(map_width, map_height);
  const int source_width = source.width();
  const int source_height = source.height();
  const std::uint8_t* source_pixels = source.pixels().data();
  Eigen::MatrixXf* channels[] = {&result->red(), &result->green(), &result->blue()};
  const std::vector<float>& map_source_x = map.source_x();
  const std::vector<float>& map_source_y = map.source_y();
  std::size_t index = 0;
  for (int row = 0; row < map_height; ++row) {
    for (int column = 0; column < map_width; ++column) {
      const float x = ClampSourceCoordinate(map_source_x[index], source_width);
      const float y = ClampSourceCoordinate(map_source_y[index], source_height);
      ++index;
      ApplySample(source_pixels, source_width, source_height, x, y, row, column, channels);
    }
  }
  return result;
}

bool ImageRemapCalculatorWithBilinear::IsValidInput(const domain::frame::RgbImage& source,
                                                    const UndistortionMap& map) {
  if (!source.IsValid()) {
    return false;
  }
  const int width = map.width();
  const int height = map.height();
  const std::size_t count =
      static_cast<std::size_t>(std::max(width, 0)) * static_cast<std::size_t>(std::max(height, 0));
  return width > 0 && height > 0 && map.source_x().size() == count &&
         map.source_y().size() == count;
}

std::shared_ptr<domain::frame::RenderedImage> ImageRemapCalculatorWithBilinear::CreateImage(
    int width, int height) {
  std::shared_ptr<domain::frame::RenderedImage> image =
      std::make_shared<domain::frame::RenderedImage>();
  image->red().resize(height, width);
  image->green().resize(height, width);
  image->blue().resize(height, width);
  return image;
}

float ImageRemapCalculatorWithBilinear::ClampSourceCoordinate(float value, int size) {
  return std::isfinite(value) ? std::clamp(value, kMinSourceCoordinate_, static_cast<float>(size))
                              : 0.0f;
}

void ImageRemapCalculatorWithBilinear::ApplySample(const std::uint8_t* pixels, int width,
                                                   int height, float x, float y, int row,
                                                   int column, Eigen::MatrixXf* const* channels) {
  const int last_column = width - 1;
  const int last_row = height - 1;
  const std::size_t stride =
      static_cast<std::size_t>(width) * domain::frame::RgbImage::kChannelCount_;
  const float floor_x = std::floor(x);
  const float floor_y = std::floor(y);
  const float a = x - floor_x;
  const float b = y - floor_y;
  const int x0 = std::clamp(static_cast<int>(floor_x), 0, last_column);
  const int x1 = std::clamp(static_cast<int>(floor_x) + 1, 0, last_column);
  const int y0 = std::clamp(static_cast<int>(floor_y), 0, last_row);
  const int y1 = std::clamp(static_cast<int>(floor_y) + 1, 0, last_row);
  const std::uint8_t* row0 = pixels + static_cast<std::size_t>(y0) * stride;
  const std::uint8_t* row1 = pixels + static_cast<std::size_t>(y1) * stride;
  const std::size_t offset0 =
      static_cast<std::size_t>(x0) * domain::frame::RgbImage::kChannelCount_;
  const std::size_t offset1 =
      static_cast<std::size_t>(x1) * domain::frame::RgbImage::kChannelCount_;
  for (std::size_t channel = 0; channel < domain::frame::RgbImage::kChannelCount_; ++channel) {
    const float value00 = static_cast<float>(row0[offset0 + channel]);
    const float value10 = static_cast<float>(row0[offset1 + channel]);
    const float value01 = static_cast<float>(row1[offset0 + channel]);
    const float value11 = static_cast<float>(row1[offset1 + channel]);
    const float value = (1.0f - a) * (1.0f - b) * value00 + a * (1.0f - b) * value10 +
                        (1.0f - a) * b * value01 + a * b * value11;
    (*channels[channel])(row, column) = value / kMaxCodeValue_;
  }
}

}  // namespace phase::core::geometry
