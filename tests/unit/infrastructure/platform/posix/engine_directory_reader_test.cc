#include "infrastructure/platform/posix/engine_directory_reader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <system_error>

namespace phase::infrastructure::platform::posix {

TEST(EngineDirectoryReaderTest, ReturnsTheAbsoluteFolderOfTheBinaryHoldingTheEngine) {
  const std::optional<std::filesystem::path> directory = EngineDirectoryReader::Run();
  ASSERT_TRUE(directory.has_value()) << "the test binary contains the engine library";
  EXPECT_TRUE(directory->is_absolute());
  std::error_code error;
  EXPECT_TRUE(std::filesystem::is_directory(*directory, error));
  EXPECT_FALSE(std::filesystem::is_empty(*directory, error));
}

TEST(EngineDirectoryReaderTest, ReturnsTheSameFolderOnEveryCall) {
  EXPECT_EQ(EngineDirectoryReader::Run(), EngineDirectoryReader::Run());
}

}  // namespace phase::infrastructure::platform::posix
