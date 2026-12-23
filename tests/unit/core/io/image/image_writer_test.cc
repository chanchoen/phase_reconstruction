#include "core/io/image/image_writer.h"

#include <gtest/gtest.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <memory>

#include "core/io/image/image_reader.h"
#include "core/support/image_test_support.h"

namespace phase::core::io {

using test_support::MakeGradientImage;
using test_support::ScopedTempDirectory;

static std::array<unsigned char, 8> ReadSignature(const std::filesystem::path& path) {
  std::array<unsigned char, 8> signature = {};
  std::ifstream file(path, std::ios::binary);
  file.read(reinterpret_cast<char*>(signature.data()), signature.size());
  return signature;
}

TEST(ImageWriterTest, WritesPngSignature) {
  ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "out.png";
  ASSERT_TRUE(ImageWriter::Run(MakeGradientImage(3, 2), path));
  const std::array<unsigned char, 8> expected = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
  EXPECT_EQ(ReadSignature(path), expected);
}

TEST(ImageWriterTest, WritesJpegSignatureForJpegExtensions) {
  ScopedTempDirectory directory;
  for (const auto* name : {"out.jpg", "out.jpeg", "OUT.JPEG"}) {
    const std::filesystem::path path = directory.path() / name;
    ASSERT_TRUE(ImageWriter::Run(MakeGradientImage(9, 9), path)) << name;
    const std::array<unsigned char, 8> signature = ReadSignature(path);
    EXPECT_EQ(signature[0], 0xFF) << name;
    EXPECT_EQ(signature[1], 0xD8) << name;
  }
}

TEST(ImageWriterTest, ReplacesExistingFile) {
  ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "out.png";
  ASSERT_TRUE(ImageWriter::Run(MakeGradientImage(40, 40), path));
  const domain::frame::RgbImage smaller = MakeGradientImage(2, 3);
  ASSERT_TRUE(ImageWriter::Run(smaller, path));
  const std::shared_ptr<domain::frame::RgbImage> decoded = ImageReader::Run(path);
  ASSERT_NE(decoded, nullptr);
  EXPECT_EQ(decoded->width(), 2);
  EXPECT_EQ(decoded->height(), 3);
  EXPECT_EQ(decoded->pixels(), smaller.pixels());
}

TEST(ImageWriterTest, RejectsInvalidImages) {
  ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "out.png";
  EXPECT_FALSE(ImageWriter::Run(domain::frame::RgbImage{}, path));

  domain::frame::RgbImage mismatched = MakeGradientImage(4, 4);
  mismatched.pixels().pop_back();
  EXPECT_FALSE(ImageWriter::Run(mismatched, path));

  domain::frame::RgbImage negative = MakeGradientImage(4, 4);
  negative.set_width(-4);
  EXPECT_FALSE(ImageWriter::Run(negative, path));
  EXPECT_FALSE(std::filesystem::exists(path));
}

TEST(ImageWriterTest, RejectsUnsupportedExtensionAndMissingDirectory) {
  ScopedTempDirectory directory;
  const domain::frame::RgbImage image = MakeGradientImage(4, 4);
  EXPECT_FALSE(ImageWriter::Run(image, directory.path() / "out.bmp"));
  EXPECT_FALSE(ImageWriter::Run(image, directory.path() / "out"));
  EXPECT_FALSE(ImageWriter::Run(image, directory.path() / "missing" / "out.png"));
}

}  // namespace phase::core::io
