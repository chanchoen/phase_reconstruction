#include "core/io/image/rgb_image_jpeg_converter.h"

#include <cstddef>
#include <limits>

#include "wrapped_external/stb_image_write_include.h"

namespace phase::core::io {

std::vector<std::uint8_t> RgbImageJpegConverter::Run(const domain::frame::RgbImage& image,
                                                     int quality) {
  std::vector<std::uint8_t> encoded;
  const int channel_count = static_cast<int>(domain::frame::RgbImage::kChannelCount_);
  if (!image.IsValid() || image.width() > std::numeric_limits<int>::max() / channel_count) {
    return encoded;
  }
  if (stbi_write_jpg_to_func(&RgbImageJpegConverter::AppendBytes, &encoded, image.width(),
                             image.height(), channel_count, image.pixels().data(), quality) == 0) {
    encoded.clear();
  }
  return encoded;
}

void RgbImageJpegConverter::AppendBytes(void* context, void* data, int size) {
  if (size <= 0) {
    return;
  }
  std::vector<std::uint8_t>& encoded = *static_cast<std::vector<std::uint8_t>*>(context);
  const std::uint8_t* bytes = static_cast<const std::uint8_t*>(data);
  encoded.insert(encoded.end(), bytes, bytes + static_cast<std::size_t>(size));
}

}  // namespace phase::core::io
