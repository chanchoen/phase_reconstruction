#include "core/io/image/image_file_lister.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "core/io/path/path_text_converter.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::io {

using ::phase::test_support::ScopedTempDirectory;

static std::vector<std::string> FileNames(const std::vector<std::filesystem::path>& paths) {
  std::vector<std::string> names;
  for (const std::filesystem::path& path : paths) {
    names.push_back(PathTextConverter::Run(path.filename()));
  }
  return names;
}

TEST(ImageFileLister, ListsPngAndJpegFilesInNaturalOrder) {
  const ScopedTempDirectory directory;
  for (const char* name : {"frame_10.png", "frame_9.png", "frame_100.png", "frame_000011.jpg",
                           "IMG_2.JPEG", "IMG_10.Jpg", "frame_1000000.png", "frame_999999.png"}) {
    std::ofstream(directory.path() / name) << "";
  }
  std::ofstream(directory.path() / "notes.txt") << "not an image";
  std::filesystem::create_directories(directory.path() / "nested.png");
  EXPECT_EQ(FileNames(ImageFileLister::Run(directory.path())),
            (std::vector<std::string>{"IMG_2.JPEG", "IMG_10.Jpg", "frame_9.png", "frame_10.png",
                                      "frame_000011.jpg", "frame_100.png", "frame_999999.png",
                                      "frame_1000000.png"}));
}

TEST(ImageFileLister, AMissingFolderHasNoImages) {
  const ScopedTempDirectory directory;
  EXPECT_TRUE(ImageFileLister::Run(directory.path() / "absent").empty());
}

}  // namespace phase::core::io
