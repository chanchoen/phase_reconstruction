#include "domain/frame/view_image_source.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>

namespace phase::domain::frame {

TEST(ViewImageSourceTest, StartsNamingNoImage) {
  const ViewImageSource source;
  EXPECT_EQ(source.kind(), ViewImageSourceKind::kStoredImage);
  EXPECT_TRUE(source.path().empty());
  EXPECT_EQ(source.stored_id(), 0u);
  EXPECT_EQ(source.decoded_width(), 0);
  EXPECT_EQ(source.decoded_height(), 0);
  EXPECT_EQ(source.orientation(), 1);
  EXPECT_EQ(source.width(), 0);
  EXPECT_EQ(source.height(), 0);
  EXPECT_FALSE(source.IsValid());
}

TEST(ViewImageSourceTest, KeepsTheFieldsItIsGiven) {
  ViewImageSource source;
  source.set_kind(ViewImageSourceKind::kSavedFile);
  source.set_path("a.jpg");
  source.set_stored_id(7);
  source.set_decoded_width(16);
  source.set_decoded_height(12);
  source.set_orientation(6);
  source.set_width(8);
  source.set_height(6);
  EXPECT_EQ(source.kind(), ViewImageSourceKind::kSavedFile);
  EXPECT_EQ(source.path(), std::filesystem::path("a.jpg"));
  EXPECT_EQ(source.stored_id(), 7u);
  EXPECT_EQ(source.decoded_width(), 16);
  EXPECT_EQ(source.decoded_height(), 12);
  EXPECT_EQ(source.orientation(), 6);
  EXPECT_EQ(source.width(), 8);
  EXPECT_EQ(source.height(), 6);
}

TEST(ViewImageSourceTest, AStoredImageNeedsItsIdAndASize) {
  ViewImageSource source;
  source.set_width(4);
  source.set_height(3);
  EXPECT_FALSE(source.IsValid());
  source.set_stored_id(1);
  EXPECT_TRUE(source.IsValid());
  source.set_height(0);
  EXPECT_FALSE(source.IsValid());
}

TEST(ViewImageSourceTest, ASavedFileNeedsAPathAndASize) {
  ViewImageSource saved;
  saved.set_kind(ViewImageSourceKind::kSavedFile);
  EXPECT_FALSE(saved.IsValid());
  saved.set_path("a.jpg");
  EXPECT_FALSE(saved.IsValid());
  saved.set_width(4);
  saved.set_height(3);
  EXPECT_TRUE(saved.IsValid());
}

TEST(ViewImageSourceTest, ACopyOfASourceSharesItsHold) {
  const std::shared_ptr<const int> held = std::make_shared<const int>(1);
  ViewImageSource source;
  EXPECT_EQ(source.hold(), nullptr);
  source.set_hold(held);
  const ViewImageSource copy = source;
  EXPECT_EQ(copy.hold(), held);
  EXPECT_EQ(held.use_count(), 3);
}

}  // namespace phase::domain::frame
