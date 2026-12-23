#include "domain/frame/view_image.h"

#include <gtest/gtest.h>

#include <memory>

#include "domain/frame/rgb_image.h"
#include "domain/frame/view_image_source.h"

namespace phase::domain::frame {

TEST(ViewImageTest, StartsEmptyWithoutCodesOrSource) {
  const ViewImage image;
  EXPECT_EQ(image.width(), 0);
  EXPECT_EQ(image.height(), 0);
  EXPECT_EQ(image.codes(), nullptr);
  EXPECT_EQ(image.source(), nullptr);
  EXPECT_TRUE(image.IsValid());
}

TEST(ViewImageTest, KeepsTheFieldsItIsGiven) {
  const std::shared_ptr<const RgbImage> codes = std::make_shared<const RgbImage>();
  const std::shared_ptr<const ViewImageSource> source = std::make_shared<const ViewImageSource>();
  ViewImage image;
  image.set_width(4);
  image.set_height(3);
  image.set_codes(codes);
  image.set_source(source);
  EXPECT_EQ(image.width(), 4);
  EXPECT_EQ(image.height(), 3);
  EXPECT_EQ(image.codes(), codes);
  EXPECT_EQ(image.source(), source);
}

TEST(ViewImageTest, CodesAndSourceMustMatchTheImageSize) {
  ViewImage image;
  image.set_width(4);
  image.set_height(3);
  EXPECT_FALSE(image.IsValid());
  std::shared_ptr<RgbImage> codes = std::make_shared<RgbImage>();
  codes->set_width(4);
  codes->set_height(3);
  codes->pixels().assign(4 * 3 * 3, 0);
  image.set_codes(codes);
  EXPECT_TRUE(image.IsValid());
  image.set_width(5);
  EXPECT_FALSE(image.IsValid());
}

TEST(ViewImageTest, ASourceMustMatchTheImageSize) {
  ViewImage image;
  image.set_width(4);
  image.set_height(3);
  std::shared_ptr<ViewImageSource> source = std::make_shared<ViewImageSource>();
  source->set_kind(ViewImageSourceKind::kSavedFile);
  source->set_path("a.codes");
  source->set_width(4);
  source->set_height(3);
  image.set_source(source);
  EXPECT_TRUE(image.IsValid());
  source->set_width(8);
  EXPECT_FALSE(image.IsValid());
}

TEST(ViewImageTest, ReportsItsSizeAndTheBytesItHoldsInMemory) {
  ViewImage image;
  image.set_width(5);
  image.set_height(3);
  EXPECT_TRUE(image.HasSize(5, 3));
  EXPECT_FALSE(image.HasSize(3, 5));
  EXPECT_EQ(image.ResidentBytes(), 0u);
  std::shared_ptr<RgbImage> codes = std::make_shared<RgbImage>();
  codes->set_width(5);
  codes->set_height(3);
  codes->pixels().assign(5 * 3 * 3, 0);
  image.set_codes(codes);
  EXPECT_EQ(image.ResidentBytes(), 45u);
}

}  // namespace phase::domain::frame
