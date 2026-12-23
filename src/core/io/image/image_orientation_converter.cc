#include "core/io/image/image_orientation_converter.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace phase::core::io {

domain::frame::RgbImage ImageOrientationConverter::Run(const domain::frame::RgbImage& image,
                                                       int orientation) {
  if (orientation < kMirrorHorizontal_ || orientation > kRotate270_ || !image.IsValid()) {
    return image;
  }
  const int width = image.width();
  const int height = image.height();
  const bool swaps = orientation >= kTranspose_;
  const int upright_width = swaps ? height : width;
  const int upright_height = swaps ? width : height;
  const std::vector<std::uint8_t>& source_pixels = image.pixels();
  domain::frame::RgbImage upright;
  upright.set_width(upright_width);
  upright.set_height(upright_height);
  std::vector<std::uint8_t>& upright_pixels = upright.pixels();
  upright_pixels.resize(source_pixels.size());
  for (int y = 0; y < upright_height; ++y) {
    for (int x = 0; x < upright_width; ++x) {
      int source_x = x;
      int source_y = y;
      switch (orientation) {
        case kMirrorHorizontal_:
          source_x = width - 1 - x;
          break;
        case kRotate180_:
          source_x = width - 1 - x;
          source_y = height - 1 - y;
          break;
        case kMirrorVertical_:
          source_y = height - 1 - y;
          break;
        case kTranspose_:
          source_x = y;
          source_y = x;
          break;
        case kRotate90_:
          source_x = y;
          source_y = height - 1 - x;
          break;
        case kTransverse_:
          source_x = width - 1 - y;
          source_y = height - 1 - x;
          break;
        case kRotate270_:
          source_x = width - 1 - y;
          source_y = x;
          break;
        default:
          break;
      }
      const std::size_t to =
          (static_cast<std::size_t>(y) * static_cast<std::size_t>(upright_width) +
           static_cast<std::size_t>(x)) *
          domain::frame::RgbImage::kChannelCount_;
      const std::size_t from =
          (static_cast<std::size_t>(source_y) * static_cast<std::size_t>(width) +
           static_cast<std::size_t>(source_x)) *
          domain::frame::RgbImage::kChannelCount_;
      for (std::size_t channel = 0; channel < domain::frame::RgbImage::kChannelCount_; ++channel) {
        upright_pixels[to + channel] = source_pixels[from + channel];
      }
    }
  }
  return upright;
}

}  // namespace phase::core::io
