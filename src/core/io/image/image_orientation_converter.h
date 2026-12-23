#ifndef CORE_IO_IMAGE_IMAGE_ORIENTATION_CONVERTER_H_
#define CORE_IO_IMAGE_IMAGE_ORIENTATION_CONVERTER_H_

#include "domain/frame/rgb_image.h"

namespace phase::core::io {

class ImageOrientationConverter {
 public:
  static domain::frame::RgbImage Run(const domain::frame::RgbImage& image, int orientation);

 private:
  static constexpr int kRotate270_ = 8;
  static constexpr int kTransverse_ = 7;
  static constexpr int kRotate90_ = 6;
  static constexpr int kTranspose_ = 5;
  static constexpr int kMirrorVertical_ = 4;
  static constexpr int kRotate180_ = 3;
  static constexpr int kMirrorHorizontal_ = 2;
};

}  // namespace phase::core::io

#endif  // CORE_IO_IMAGE_IMAGE_ORIENTATION_CONVERTER_H_
