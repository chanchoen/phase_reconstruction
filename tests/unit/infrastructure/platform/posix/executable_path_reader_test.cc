#include "infrastructure/platform/posix/executable_path_reader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>

namespace phase::infrastructure::platform::posix {

TEST(ExecutablePathReaderTest, FindsShellAsAbsoluteExecutable) {
  const std::optional<std::filesystem::path> shell = ExecutablePathReader::Run("sh");
  ASSERT_TRUE(shell.has_value());
  EXPECT_TRUE(shell->is_absolute());
  EXPECT_EQ(shell->filename(), "sh");
  EXPECT_TRUE(std::filesystem::is_regular_file(*shell));
}

TEST(ExecutablePathReaderTest, RejectsPathsAndUnknownNames) {
  EXPECT_FALSE(ExecutablePathReader::Run("").has_value());
  EXPECT_FALSE(ExecutablePathReader::Run("/bin/sh").has_value());
  EXPECT_FALSE(ExecutablePathReader::Run("../sh").has_value());
  EXPECT_FALSE(ExecutablePathReader::Run("phase_no_such_program_7f3a").has_value());
}

}  // namespace phase::infrastructure::platform::posix
