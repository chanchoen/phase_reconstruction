#include "core/io/image/image_reader.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "core/io/image/image_writer.h"
#include "core/support/image_test_support.h"

namespace phase::core::io {

using test_support::MakeGradientImage;
using test_support::ScopedTempDirectory;

static std::vector<char> ReadBytes(const std::filesystem::path& path) {
  std::ifstream file(path, std::ios::binary);
  return std::vector<char>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

static void WriteBytes(const std::filesystem::path& path, const std::vector<char>& bytes) {
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

TEST(ImageReaderTest, PngRoundTripIsExact) {
  ScopedTempDirectory directory;
  const domain::frame::RgbImage original = MakeGradientImage(37, 23);
  const std::filesystem::path path = directory.path() / "gradient.png";
  ASSERT_TRUE(ImageWriter::Run(original, path));

  const std::shared_ptr<domain::frame::RgbImage> decoded = ImageReader::Run(path);
  ASSERT_NE(decoded, nullptr);
  EXPECT_EQ(decoded->width(), 37);
  EXPECT_EQ(decoded->height(), 23);
  EXPECT_EQ(decoded->pixels(), original.pixels());
}

TEST(ImageReaderTest, JpegRoundTripStaysWithinCompressionTolerance) {
  ScopedTempDirectory directory;
  const domain::frame::RgbImage original = MakeGradientImage(64, 48);
  const std::filesystem::path path = directory.path() / "gradient.JPG";
  ASSERT_TRUE(ImageWriter::Run(original, path));

  const std::shared_ptr<domain::frame::RgbImage> decoded = ImageReader::Run(path);
  ASSERT_NE(decoded, nullptr);
  ASSERT_EQ(decoded->width(), 64);
  ASSERT_EQ(decoded->height(), 48);
  ASSERT_EQ(decoded->pixels().size(), original.pixels().size());
  const std::vector<std::uint8_t>& decoded_pixels = decoded->pixels();
  const std::vector<std::uint8_t>& original_pixels = original.pixels();
  double absolute_error_sum = 0.0;
  for (std::size_t offset = 0; offset < original_pixels.size(); ++offset) {
    absolute_error_sum += std::abs(static_cast<int>(decoded_pixels[offset]) -
                                   static_cast<int>(original_pixels[offset]));
  }
  EXPECT_LT(absolute_error_sum / static_cast<double>(original_pixels.size()), 6.0);
}

TEST(ImageReaderTest, DetectsFormatFromContentNotExtension) {
  ScopedTempDirectory directory;
  const domain::frame::RgbImage original = MakeGradientImage(8, 5);
  const std::filesystem::path png_path = directory.path() / "frame.png";
  ASSERT_TRUE(ImageWriter::Run(original, png_path));
  const std::filesystem::path renamed = directory.path() / "frame.jpg";
  std::filesystem::rename(png_path, renamed);

  const std::shared_ptr<domain::frame::RgbImage> decoded = ImageReader::Run(renamed);
  ASSERT_NE(decoded, nullptr);
  EXPECT_EQ(decoded->pixels(), original.pixels());
}

TEST(ImageReaderTest, ReadsPathsWithSpacesAndUnicode) {
  ScopedTempDirectory directory;
  const std::filesystem::path nested =
      directory.path() / "with space" / "\xED\x94\x84\xEB\xA0\x88\xEC\x9E\x84";
  std::filesystem::create_directories(nested);
  const domain::frame::RgbImage original = MakeGradientImage(4, 4);
  const std::filesystem::path path = nested / "frame 0001.png";
  ASSERT_TRUE(ImageWriter::Run(original, path));
  const std::shared_ptr<domain::frame::RgbImage> decoded = ImageReader::Run(path);
  ASSERT_NE(decoded, nullptr);
  EXPECT_EQ(decoded->pixels(), original.pixels());
}

TEST(ImageReaderTest, MissingFileReturnsNull) {
  ScopedTempDirectory directory;
  EXPECT_EQ(ImageReader::Run(directory.path() / "absent.png"), nullptr);
  EXPECT_EQ(ImageReader::Run(directory.path()), nullptr);
}

TEST(ImageReaderTest, EmptyAndGarbageFilesReturnNull) {
  ScopedTempDirectory directory;
  const std::filesystem::path empty = directory.path() / "empty.png";
  WriteBytes(empty, {});
  EXPECT_EQ(ImageReader::Run(empty), nullptr);

  const std::filesystem::path garbage = directory.path() / "garbage.jpg";
  WriteBytes(garbage, std::vector<char>(200, 'x'));
  EXPECT_EQ(ImageReader::Run(garbage), nullptr);
}

TEST(ImageReaderTest, TruncatedPngReturnsNull) {
  ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "frame.png";
  ASSERT_TRUE(ImageWriter::Run(MakeGradientImage(32, 32), path));
  std::vector<char> bytes = ReadBytes(path);
  ASSERT_GT(bytes.size(), 40u);
  bytes.resize(bytes.size() / 2);
  WriteBytes(path, bytes);
  EXPECT_EQ(ImageReader::Run(path), nullptr);
}

TEST(ImageReaderTest, TruncatedJpegHeaderReturnsNull) {
  ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "frame.jpg";
  ASSERT_TRUE(ImageWriter::Run(MakeGradientImage(32, 32), path));
  std::vector<char> bytes = ReadBytes(path);
  bytes.resize(20);
  WriteBytes(path, bytes);
  EXPECT_EQ(ImageReader::Run(path), nullptr);
}

}  // namespace phase::core::io
