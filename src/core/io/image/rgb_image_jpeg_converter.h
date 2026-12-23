#ifndef CORE_IO_IMAGE_RGB_IMAGE_JPEG_CONVERTER_H_
#define CORE_IO_IMAGE_RGB_IMAGE_JPEG_CONVERTER_H_

#include <cstdint>
#include <vector>

#include "domain/frame/rgb_image.h"

namespace phase::core::io {

class RgbImageJpegConverter {
 public:
  static std::vector<std::uint8_t> Run(const domain::frame::RgbImage& image, int quality);

 private:
  static void AppendBytes(void* context, void* data, int size);
};

}  // namespace phase::core::io

#endif  // CORE_IO_IMAGE_RGB_IMAGE_JPEG_CONVERTER_H_
