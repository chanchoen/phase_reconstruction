#include "core/module/input/stored_image_folder_reader.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <memory>

#include "core/io/image/image_writer.h"
#include "core/ports/common/null_progress_reporter.h"
#include "test_support/exif_jpeg_test_support.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::module {

TEST(StoredImageFolderReader, ReadsEachPhotoOnceIntoTheStoreWithItsOrientation) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path plain = directory.path() / "plain.png";
  const std::filesystem::path portrait = directory.path() / "portrait.jpg";
  ASSERT_TRUE(io::ImageWriter::Run(test_support::GrayImage(32, 16), plain));
  ASSERT_TRUE(test_support::WriteExifTaggedJpeg(portrait, 32, 16, 6));
  cache::ViewImageCache cache(1 << 20);
  const StoredImageFolder folder = StoredImageFolderReader::Run(
      {plain, portrait}, cache, std::make_shared<ports::NullProgressReporter>(), {});

  EXPECT_TRUE(folder.failure_path().empty());
  ASSERT_EQ(folder.sources().size(), 2u);
  ASSERT_NE(folder.sources()[0], nullptr);
  EXPECT_EQ(folder.sources()[0]->kind(), domain::frame::ViewImageSourceKind::kStoredImage);
  EXPECT_EQ(folder.sources()[0]->orientation(), 1);
  EXPECT_EQ(folder.sources()[1]->orientation(), 6);
  EXPECT_EQ(folder.sources()[1]->width(), 32)
      << "pixels as stored; the orientation is applied later";
  std::filesystem::remove(plain);
  const std::shared_ptr<const domain::frame::RgbImage> again = cache.Read(folder.sources()[0]);
  ASSERT_NE(again, nullptr) << "read from the store, not from the original";
  EXPECT_EQ(again->width(), 32);
}

TEST(StoredImageFolderReader, NamesAnUnreadablePhoto) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path broken = directory.path() / "broken.jpg";
  std::ofstream(broken, std::ios::binary) << "not an image";
  cache::ViewImageCache cache(1 << 20);
  const StoredImageFolder folder = StoredImageFolderReader::Run(
      {broken}, cache, std::make_shared<ports::NullProgressReporter>(), {});
  EXPECT_EQ(folder.failure_path(), broken);
}

}  // namespace phase::core::module
