#include "core/io/path/atomic_file_writer.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

static std::string FileText(const std::filesystem::path& path) {
  std::ifstream file(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

static std::vector<std::filesystem::path> DirectoryEntries(const std::filesystem::path& directory) {
  std::vector<std::filesystem::path> entries;
  for (const auto& entry : std::filesystem::directory_iterator(directory)) {
    entries.push_back(entry.path().filename());
  }
  return entries;
}

TEST(AtomicFileWriter, WritesTheContentsAndLeavesNoTemporary) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "index.json";
  ASSERT_TRUE(AtomicFileWriter::Run(path, std::string("a\r\nb\0c", 6)));
  EXPECT_EQ(FileText(path), std::string("a\r\nb\0c", 6));
  EXPECT_EQ(DirectoryEntries(directory.path()), (std::vector<std::filesystem::path>{"index.json"}));
}

TEST(AtomicFileWriter, ReplacesAnExistingFile) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "index.json";
  ASSERT_TRUE(AtomicFileWriter::Run(path, "first"));
  ASSERT_TRUE(AtomicFileWriter::Run(path, "second"));
  EXPECT_EQ(FileText(path), "second");
  EXPECT_EQ(DirectoryEntries(directory.path()).size(), 1u);
}

TEST(AtomicFileWriter, HandsTheWriterAHiddenSiblingWithTheSameExtension) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "image.png";
  std::filesystem::path seen;
  ASSERT_TRUE(AtomicFileWriter::Run(path, [&seen](const std::filesystem::path& temporary) {
    seen = temporary;
    std::ofstream file(temporary, std::ios::binary);
    file << "png";
    return static_cast<bool>(file);
  }));
  EXPECT_EQ(seen.parent_path(), path.parent_path());
  EXPECT_EQ(seen.extension(), ".png");
  EXPECT_NE(seen, path);
  EXPECT_FALSE(std::filesystem::exists(seen));
  EXPECT_EQ(FileText(path), "png");
}

TEST(AtomicFileWriter, AFailedWriteKeepsTheOldFileAndRemovesTheTemporary) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "index.json";
  ASSERT_TRUE(AtomicFileWriter::Run(path, "old"));
  EXPECT_FALSE(AtomicFileWriter::Run(path, [](const std::filesystem::path& temporary) {
    std::ofstream file(temporary, std::ios::binary);
    file << "half";
    return false;
  }));
  EXPECT_EQ(FileText(path), "old");
  EXPECT_EQ(DirectoryEntries(directory.path()), (std::vector<std::filesystem::path>{"index.json"}));
}

TEST(AtomicFileWriter, AThrowingWriterRemovesTheTemporaryAndRethrows) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "layer.usda";
  EXPECT_THROW(AtomicFileWriter::Run(path,
                                     [](const std::filesystem::path& temporary) -> bool {
                                       std::ofstream file(temporary, std::ios::binary);
                                       file << "half";
                                       file.close();
                                       throw std::runtime_error("export failed");
                                     }),
               std::runtime_error);
  EXPECT_TRUE(DirectoryEntries(directory.path()).empty());
}

TEST(AtomicFileWriter, AMissingFolderFailsWithoutAFile) {
  const test_support::ScopedTempDirectory directory;
  EXPECT_FALSE(AtomicFileWriter::Run(directory.path() / "missing" / "index.json", "text"));
  EXPECT_TRUE(DirectoryEntries(directory.path()).empty());
}

}  // namespace phase::core::io
