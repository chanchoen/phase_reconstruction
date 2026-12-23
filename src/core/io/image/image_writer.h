#ifndef CORE_IO_IMAGE_IMAGE_WRITER_H_
#define CORE_IO_IMAGE_IMAGE_WRITER_H_

#include <filesystem>
#include <string>

#include "domain/frame/rgb_image.h"

namespace phase::core::io {

class ImageWriter {
 public:
  static bool Run(const domain::frame::RgbImage& image, const std::filesystem::path& path,
                  int jpeg_quality = kJpegQuality_);

 private:
  static void AppendBytes(void* context, void* data, int size);
  static std::string LowercaseExtension(const std::filesystem::path& path);

  static constexpr int kJpegQuality_ = 95;
};

}  // namespace phase::core::io

#endif  // CORE_IO_IMAGE_IMAGE_WRITER_H_
