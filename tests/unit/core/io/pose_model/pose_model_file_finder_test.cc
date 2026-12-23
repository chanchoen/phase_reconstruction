#include "core/io/pose_model/pose_model_file_finder.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <vector>

#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

using ::phase::test_support::ScopedTempDirectory;

TEST(PoseModelFileFinder, AModelIsAFolderWithACamerasFile) {
  const ScopedTempDirectory directory;
  EXPECT_FALSE(PoseModelFileFinder::HasModel(directory.path()));
  std::ofstream(directory.path() / "cameras.bin") << "";
  EXPECT_TRUE(PoseModelFileFinder::HasModel(directory.path()));
  EXPECT_FALSE(PoseModelFileFinder::HasModel(directory.path() / "missing"));
}

TEST(PoseModelFileFinder, FilesAreTheModelFilesThatExistBinaryFirst) {
  const ScopedTempDirectory directory;
  std::ofstream(directory.path() / "points3D.txt") << "";
  std::ofstream(directory.path() / "cameras.bin") << "";
  std::ofstream(directory.path() / "notes.txt") << "";
  EXPECT_EQ(PoseModelFileFinder::Files(directory.path()),
            (std::vector<std::filesystem::path>{directory.path() / "cameras.bin",
                                                directory.path() / "points3D.txt"}));
}

}  // namespace phase::core::io
