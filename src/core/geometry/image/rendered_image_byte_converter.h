#ifndef CORE_GEOMETRY_IMAGE_RENDERED_IMAGE_BYTE_CONVERTER_H_
#define CORE_GEOMETRY_IMAGE_RENDERED_IMAGE_BYTE_CONVERTER_H_

#include <cstdint>

#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"

namespace phase::core::geometry {

class RenderedImageByteConverter {
 public:
  static domain::frame::RgbImage Run(const domain::frame::RenderedImage& image);

 private:
  static std::uint8_t ToByte(float value);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_IMAGE_RENDERED_IMAGE_BYTE_CONVERTER_H_
