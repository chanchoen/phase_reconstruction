#include "core/io/binary/binary_file_reader.h"

#include <gtest/gtest.h>

#include <fstream>

#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

TEST(BinaryFileReaderTest, ReadsEveryByteOfAFile) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "bytes.bin";
  std::ofstream(path, std::ios::binary).write("\x00\x01\xff\r\n", 5);
  const std::optional<std::vector<std::uint8_t>> bytes = BinaryFileReader::Run(path);
  ASSERT_TRUE(bytes.has_value());
  EXPECT_EQ(*bytes, (std::vector<std::uint8_t>{0x00, 0x01, 0xff, '\r', '\n'}));
}

TEST(BinaryFileReaderTest, AMissingFileGivesNothing) {
  const test_support::ScopedTempDirectory directory;
  EXPECT_FALSE(BinaryFileReader::Run(directory.path() / "missing.bin").has_value());
}

}  // namespace phase::core::io
