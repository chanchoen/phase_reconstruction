#include "core/module/input/stored_mask_folder_reader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>

#include "core/io/image/image_writer.h"
#include "core/ports/common/null_progress_reporter.h"
#include "test_support/exif_jpeg_test_support.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::module {

TEST(StoredMaskFolderReader, ReadsTheMaskOfEachImageOnceIntoTheStore) {
  const test_support::ScopedTempDirectory directory;
  std::filesystem::create_directories(directory.path() / "sub");
  ASSERT_TRUE(io::ImageWriter::Run(test_support::GrayImage(32, 16), directory.path() / "a.png"));
  ASSERT_TRUE(io::ImageWriter::Run(test_support::GrayImage(32, 16),
                                   directory.path() / "sub" / "b.jpg.png"));
  cache::ViewImageCache cache(1 << 20);
  const StoredMaskFolder folder =
      StoredMaskFolderReader::Run(directory.path(), {"a.jpg", "sub/b.jpg", "missing.jpg"}, cache,
                                  std::make_shared<ports::NullProgressReporter>(), {});

  ASSERT_EQ(folder.sources().size(), 3u);
  EXPECT_EQ(folder.mask_count(), 2u);
  ASSERT_NE(folder.sources()[0], nullptr);
  ASSERT_NE(folder.sources()[1], nullptr);
  EXPECT_EQ(folder.sources()[2], nullptr) << "an image without a mask keeps full weight";
  std::filesystem::remove_all(directory.path());
  const std::shared_ptr<const domain::frame::RgbImage> mask = cache.Read(folder.sources()[0]);
  ASSERT_NE(mask, nullptr) << "read from the store, not from the mask file";
  EXPECT_EQ(mask->width(), 32);
  EXPECT_EQ(mask->height(), 16);
}

TEST(StoredMaskFolderReader, ANameOutsideTheFolderHasNoMask) {
  const test_support::ScopedTempDirectory directory;
  cache::ViewImageCache cache(1 << 20);
  const StoredMaskFolder folder =
      StoredMaskFolderReader::Run(directory.path() / "masks", {"../a.jpg"}, cache,
                                  std::make_shared<ports::NullProgressReporter>(), {});
  ASSERT_EQ(folder.sources().size(), 1u);
  EXPECT_EQ(folder.sources()[0], nullptr);
  EXPECT_EQ(folder.mask_count(), 0u);
}

}  // namespace phase::core::module
