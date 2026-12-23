#include "core/io/image/image_writer.h"

#include <cstddef>
#include <fstream>
#include <limits>
#include <vector>

#include "wrapped_external/stb_image_write_include.h"

#include "core/io/image/rgb_image_jpeg_converter.h"
#include "core/io/path/path_text_converter.h"
#include "core/io/text/lower_case_text_converter.h"

namespace phase::core::io {

bool ImageWriter::Run(const domain::frame::RgbImage& image, const std::filesystem::path& path,
                      int jpeg_quality) {
  if (!image.IsValid()) {
    return false;
  }
  const int channel_count = static_cast<int>(domain::frame::RgbImage::kChannelCount_);
  if (image.width() > std::numeric_limits<int>::max() / channel_count) {
    return false;
  }
  const std::string extension = LowercaseExtension(path);
  std::string encoded;
  if (extension == ".png") {
    if (stbi_write_png_to_func(&ImageWriter::AppendBytes, &encoded, image.width(), image.height(),
                               channel_count, image.pixels().data(),
                               image.width() * channel_count) == 0) {
      return false;
    }
  } else if (extension == ".jpg" || extension == ".jpeg") {
    const std::vector<std::uint8_t> jpeg = RgbImageJpegConverter::Run(image, jpeg_quality);
    encoded.assign(jpeg.begin(), jpeg.end());
  } else {
    return false;
  }
  if (encoded.empty()) {
    return false;
  }
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  if (!file) {
    return false;
  }
  file.write(encoded.data(), static_cast<std::streamsize>(encoded.size()));
  file.close();
  return !file.fail();
}

void ImageWriter::AppendBytes(void* context, void* data, int size) {
  if (size <= 0) {
    return;
  }
  static_cast<std::string*>(context)->append(static_cast<const char*>(data),
                                             static_cast<std::size_t>(size));
}

std::string ImageWriter::LowercaseExtension(const std::filesystem::path& path) {
  return LowerCaseTextConverter::Run(PathTextConverter::Run(path.extension()));
}

}  // namespace phase::core::io
