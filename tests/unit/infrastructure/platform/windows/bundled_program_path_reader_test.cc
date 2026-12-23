#include "infrastructure/platform/windows/bundled_program_path_reader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <system_error>

#include "infrastructure/platform/windows/engine_directory_reader.h"

namespace phase::infrastructure::platform::windows {

TEST(BundledProgramPathReaderTest, PointsIntoAProgramBinFolderNextToTheEngineBinary) {
  const std::optional<std::filesystem::path> path = BundledProgramPathReader::Run("viewer");
  ASSERT_TRUE(path.has_value()) << "the test binary contains the engine library";
  EXPECT_TRUE(path->is_absolute());
  EXPECT_EQ(path->filename(), std::filesystem::path(L"viewer.exe"));
  EXPECT_EQ(path->parent_path().filename(), std::filesystem::path(L"bin"));
  EXPECT_EQ(path->parent_path().parent_path().filename(), std::filesystem::path(L"viewer"));
  const std::optional<std::filesystem::path> engine = EngineDirectoryReader::Run();
  ASSERT_TRUE(engine.has_value());
  EXPECT_EQ(path->parent_path().parent_path().parent_path(), *engine);
  std::error_code error;
  EXPECT_TRUE(std::filesystem::is_directory(*engine, error));
}

TEST(BundledProgramPathReaderTest, UsesTheProgramNameForBothFolderAndExecutable) {
  const std::optional<std::filesystem::path> path = BundledProgramPathReader::Run("ffmpeg");
  ASSERT_TRUE(path.has_value());
  EXPECT_EQ(path->filename(), std::filesystem::path(L"ffmpeg.exe"));
  EXPECT_EQ(path->parent_path().parent_path().filename(), std::filesystem::path(L"ffmpeg"));
}

}  // namespace phase::infrastructure::platform::windows
