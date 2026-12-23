#ifndef CORE_IO_IMAGE_IMAGE_READER_H_
#define CORE_IO_IMAGE_IMAGE_READER_H_

#include <filesystem>
#include <memory>

#include "domain/frame/rgb_image.h"

namespace phase::core::io {

class ImageReader {
 public:
  static std::shared_ptr<domain::frame::RgbImage> Run(const std::filesystem::path& path);
};

}  // namespace phase::core::io

#endif  // CORE_IO_IMAGE_IMAGE_READER_H_
