#ifndef TEST_UNIT_TEST_SUPPORT_EXIF_JPEG_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_EXIF_JPEG_TEST_SUPPORT_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

#include "core/io/image/image_writer.h"
#include "domain/frame/rgb_image.h"

namespace phase::test_support {

inline domain::frame::RgbImage GrayImage(int width, int height) {
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  image.pixels().assign(static_cast<std::size_t>(width * height * 3), 128);
  return image;
}

inline bool WriteExifTaggedJpeg(const std::filesystem::path& path, int width, int height,
                                std::uint16_t orientation) {
  if (!core::io::ImageWriter::Run(GrayImage(width, height), path)) {
    return false;
  }
  std::vector<std::uint8_t> bytes;
  {
    std::ifstream file(path, std::ios::binary);
    bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
  }
  const std::vector<std::uint8_t> tiff = {'I',
                                          'I',
                                          42,
                                          0,
                                          8,
                                          0,
                                          0,
                                          0,
                                          1,
                                          0,
                                          0x12,
                                          0x01,
                                          3,
                                          0,
                                          1,
                                          0,
                                          0,
                                          0,
                                          static_cast<std::uint8_t>(orientation),
                                          0,
                                          0,
                                          0,
                                          0,
                                          0,
                                          0,
                                          0};
  std::vector<std::uint8_t> segment = {
      0xFF, 0xE1, 0, static_cast<std::uint8_t>(tiff.size() + 8), 'E', 'x', 'i', 'f', 0, 0};
  segment.insert(segment.end(), tiff.begin(), tiff.end());
  bytes.insert(bytes.begin() + 2, segment.begin(), segment.end());
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  file.write(reinterpret_cast<const char*>(bytes.data()),
             static_cast<std::streamsize>(bytes.size()));
  return static_cast<bool>(file);
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_EXIF_JPEG_TEST_SUPPORT_H_
