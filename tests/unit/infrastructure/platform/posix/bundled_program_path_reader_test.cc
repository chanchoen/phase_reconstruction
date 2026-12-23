#include "infrastructure/platform/posix/bundled_program_path_reader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <system_error>

#include "infrastructure/platform/posix/engine_directory_reader.h"

namespace phase::infrastructure::platform::posix {

TEST(BundledProgramPathReaderTest, PointsIntoAProgramBinFolderNextToTheEngineBinary) {
  const std::optional<std::filesystem::path> path = BundledProgramPathReader::Run("viewer");
  ASSERT_TRUE(path.has_value()) << "the test binary contains the engine library";
  EXPECT_TRUE(path->is_absolute());
  EXPECT_EQ(path->filename(), "viewer");
  EXPECT_EQ(path->parent_path().filename(), "bin");
  EXPECT_EQ(path->parent_path().parent_path().filename(), "viewer");
  const std::optional<std::filesystem::path> engine = EngineDirectoryReader::Run();
  ASSERT_TRUE(engine.has_value());
  EXPECT_EQ(path->parent_path().parent_path().parent_path(), *engine);
  std::error_code error;
  EXPECT_TRUE(std::filesystem::is_directory(*engine, error));
}

TEST(BundledProgramPathReaderTest, UsesTheProgramNameForBothFolderAndExecutable) {
  const std::optional<std::filesystem::path> path = BundledProgramPathReader::Run("ffmpeg");
  ASSERT_TRUE(path.has_value());
  EXPECT_EQ(path->filename(), "ffmpeg");
  EXPECT_EQ(path->parent_path().parent_path().filename(), "ffmpeg");
}

}  // namespace phase::infrastructure::platform::posix
