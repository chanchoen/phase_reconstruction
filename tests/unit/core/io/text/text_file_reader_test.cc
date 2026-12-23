#include "core/io/text/text_file_reader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

TEST(TextFileReader, ReadsEveryByteUnchanged) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "frames.txt";
  const std::string bytes("a\r\nb\0c\n", 7);
  {
    std::ofstream file(path, std::ios::binary);
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  }
  EXPECT_EQ(TextFileReader::Run(path), std::optional<std::string>(bytes));
}

TEST(TextFileReader, AnEmptyFileIsEmptyText) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "empty.txt";
  { std::ofstream file(path, std::ios::binary); }
  EXPECT_EQ(TextFileReader::Run(path), std::optional<std::string>(""));
}

TEST(TextFileReader, AMissingFileHasNoText) {
  const test_support::ScopedTempDirectory directory;
  EXPECT_FALSE(TextFileReader::Run(directory.path() / "missing.txt").has_value());
}

}  // namespace phase::core::io
