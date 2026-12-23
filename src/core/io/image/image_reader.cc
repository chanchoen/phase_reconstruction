#include "core/io/image/image_reader.h"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <limits>
#include <system_error>
#include <vector>

#include "wrapped_external/stb_image_include.h"

namespace phase::core::io {

std::shared_ptr<domain::frame::RgbImage> ImageReader::Run(const std::filesystem::path& path) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error)) {
    return nullptr;
  }
  const std::uintmax_t file_size = std::filesystem::file_size(path, error);
  if (error || file_size == 0 ||
      file_size > static_cast<std::uintmax_t>(std::numeric_limits<int>::max())) {
    return nullptr;
  }
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    return nullptr;
  }
  std::vector<unsigned char> bytes(static_cast<std::size_t>(file_size));
  file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  if (file.gcount() != static_cast<std::streamsize>(bytes.size())) {
    return nullptr;
  }

  int width = 0;
  int height = 0;
  int file_channels = 0;
  stbi_uc* decoded = stbi_load_from_memory(
      bytes.data(), static_cast<int>(bytes.size()), &width, &height, &file_channels,
      static_cast<int>(domain::frame::RgbImage::kChannelCount_));
  if (decoded == nullptr) {
    return nullptr;
  }
  std::shared_ptr<domain::frame::RgbImage> image = std::make_shared<domain::frame::RgbImage>();
  image->set_width(width);
  image->set_height(height);
  const std::size_t byte_count = static_cast<std::size_t>(width) *
                                 static_cast<std::size_t>(height) *
                                 domain::frame::RgbImage::kChannelCount_;
  image->pixels().assign(decoded, decoded + byte_count);
  stbi_image_free(decoded);
  if (!image->IsValid()) {
    return nullptr;
  }
  return image;
}

}  // namespace phase::core::io
