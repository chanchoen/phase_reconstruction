#include "core/io/image/exif_orientation_reader.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <system_error>
#include <vector>

#include "core/io/image/image_writer.h"
#include "domain/frame/rgb_image.h"

namespace phase::core::io {

static void PutNumber(std::vector<std::uint8_t>& tiff, bool is_little_endian, std::uint32_t number,
                      int bytes) {
  for (int index = 0; index < bytes; ++index) {
    const int shift = is_little_endian ? 8 * index : 8 * (bytes - 1 - index);
    tiff.push_back(static_cast<std::uint8_t>((number >> shift) & 0xFF));
  }
}

static std::vector<std::uint8_t> TiffWithOrientation(bool is_little_endian, std::uint16_t type,
                                                     std::uint32_t value) {
  std::vector<std::uint8_t> tiff;
  tiff.push_back(is_little_endian ? 'I' : 'M');
  tiff.push_back(is_little_endian ? 'I' : 'M');
  PutNumber(tiff, is_little_endian, 42, 2);
  PutNumber(tiff, is_little_endian, 8, 4);
  PutNumber(tiff, is_little_endian, 2, 2);
  PutNumber(tiff, is_little_endian, 0x010F, 2);
  PutNumber(tiff, is_little_endian, 2, 2);
  PutNumber(tiff, is_little_endian, 4, 4);
  PutNumber(tiff, is_little_endian, 0x41424300, 4);
  PutNumber(tiff, is_little_endian, 0x0112, 2);
  PutNumber(tiff, is_little_endian, type, 2);
  PutNumber(tiff, is_little_endian, 1, 4);
  if (type == 3) {
    PutNumber(tiff, is_little_endian, value, 2);
    PutNumber(tiff, is_little_endian, 0, 2);
  } else {
    PutNumber(tiff, is_little_endian, value, 4);
  }
  PutNumber(tiff, is_little_endian, 0, 4);
  return tiff;
}

static std::vector<std::uint8_t> JpegHeaderWith(const std::vector<std::uint8_t>& tiff) {
  std::vector<std::uint8_t> bytes = {0xFF, 0xD8, 0xFF, 0xE0, 0x00, 0x04, 0x00, 0x00};
  const std::size_t length = tiff.size() + 8;
  bytes.insert(bytes.end(), {0xFF, 0xE1, static_cast<std::uint8_t>(length >> 8),
                             static_cast<std::uint8_t>(length & 0xFF), 'E', 'x', 'i', 'f', 0, 0});
  bytes.insert(bytes.end(), tiff.begin(), tiff.end());
  bytes.insert(bytes.end(), {0xFF, 0xDA, 0x00, 0x02});
  return bytes;
}

static domain::frame::RgbImage NumberedImage(int width, int height) {
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  std::vector<std::uint8_t>& pixels = image.pixels();
  for (int index = 0; index < width * height; ++index) {
    pixels.insert(pixels.end(), {static_cast<std::uint8_t>(index), 0, 0});
  }
  return image;
}

TEST(ExifOrientationReader, ReadsTheOrientationOfJpegAndPngHeadersInBothByteOrders) {
  const ExifOrientation little =
      ExifOrientationReader::FromBytes(JpegHeaderWith(TiffWithOrientation(true, 3, 6)));
  EXPECT_TRUE(little.is_tagged());
  EXPECT_TRUE(little.is_supported());
  EXPECT_EQ(little.value(), 6);
  EXPECT_TRUE(little.NeedsTransform());
  const ExifOrientation big =
      ExifOrientationReader::FromBytes(JpegHeaderWith(TiffWithOrientation(false, 3, 3)));
  EXPECT_EQ(big.value(), 3);

  std::vector<std::uint8_t> png = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
  const std::vector<std::uint8_t> tiff = TiffWithOrientation(true, 3, 8);
  png.insert(png.end(), {0, 0, 0, static_cast<std::uint8_t>(tiff.size()), 'e', 'X', 'I', 'f'});
  png.insert(png.end(), tiff.begin(), tiff.end());
  png.insert(png.end(), {0, 0, 0, 0});
  EXPECT_EQ(ExifOrientationReader::FromBytes(png).value(), 8);
}

TEST(ExifOrientationReader, FlagsUnsupportedValuesAndReadsUntaggedFilesAsUpright) {
  const ExifOrientation odd =
      ExifOrientationReader::FromBytes(JpegHeaderWith(TiffWithOrientation(true, 3, 9)));
  EXPECT_TRUE(odd.is_tagged());
  EXPECT_FALSE(odd.is_supported());
  EXPECT_FALSE(odd.NeedsTransform());
  const ExifOrientation upright =
      ExifOrientationReader::FromBytes(JpegHeaderWith(TiffWithOrientation(true, 3, 1)));
  EXPECT_TRUE(upright.is_tagged());
  EXPECT_FALSE(upright.NeedsTransform());
  EXPECT_FALSE(ExifOrientationReader::FromBytes({0xFF, 0xD8, 0xFF, 0xDA}).is_tagged());
  EXPECT_FALSE(ExifOrientationReader::FromBytes({'G', 'I', 'F', '8'}).is_tagged());
  EXPECT_FALSE(ExifOrientationReader::FromBytes({0xFF, 0xD8, 0xFF, 0xE1, 0xFF, 0xFF}).is_tagged());
}

TEST(ExifOrientationReader, ReadsATaggedJpegFile) {
  std::random_device device;
  const std::filesystem::path path =
      std::filesystem::temp_directory_path() / ("phase_exif_" + std::to_string(device()) + ".jpg");
  ASSERT_TRUE(ImageWriter::Run(NumberedImage(8, 4), path));
  std::vector<std::uint8_t> bytes;
  {
    std::ifstream file(path, std::ios::binary);
    bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
  }
  std::vector<std::uint8_t> app1 = JpegHeaderWith(TiffWithOrientation(true, 3, 6));
  bytes.insert(bytes.begin() + 2, app1.begin() + 2, app1.end() - 4);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
  }
  EXPECT_EQ(ExifOrientationReader::Run(path).value(), 6);
  std::error_code error;
  std::filesystem::remove(path, error);
  EXPECT_FALSE(ExifOrientationReader::Run(path).is_tagged());
}

}  // namespace phase::core::io
