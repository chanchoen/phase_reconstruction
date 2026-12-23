#include "infrastructure/platform/posix/engine_directory_reader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <string>
#include <system_error>

#include "core/io/path/path_text_converter.h"
#include "infrastructure/platform/posix/process_output_reader.h"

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

#if !defined(__APPLE__)
TEST(EngineDirectoryReaderTest, IsTheFolderOfTheRunningProgram) {
  const std::filesystem::path program = std::filesystem::read_symlink("/proc/self/exe");
  EXPECT_EQ(EngineDirectoryReader::Run(), program.parent_path());
}

TEST(EngineDirectoryReaderTest, IsTheFolderOfAProgramTheShellFindsOnThePath) {
  const std::filesystem::path program = std::filesystem::read_symlink("/proc/self/exe");
  const ProcessOutput output = ProcessOutputReader::Run(
      "/bin/sh", {"-c", "cd / && PATH=\"$1\" && export PATH && exec \"$2\" \"$3\"", "sh",
                  core::io::PathTextConverter::Run(program.parent_path()),
                  core::io::PathTextConverter::Run(program.filename()),
                  "--gtest_filter=EngineDirectoryReaderTest.IsTheFolderOfTheRunningProgram"});
  EXPECT_EQ(output.exit_code(), 0) << output.standard_output();
}
#endif

}  // namespace phase::infrastructure::platform::posix
