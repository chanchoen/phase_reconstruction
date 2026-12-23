#include "core/module/reconstruction/pose_solve/sfm_image_reader.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>

namespace phase::core::module {

static std::shared_ptr<const domain::frame::RgbImage> WideImage(std::uint8_t shade) {
  std::shared_ptr<domain::frame::RgbImage> image = std::make_shared<domain::frame::RgbImage>();
  image->set_width(6);
  image->set_height(2);
  image->pixels().assign(6 * 2 * domain::frame::RgbImage::kChannelCount_, shade);
  return image;
}

static domain::frame::ViewImageSource OrientedAs(int orientation) {
  domain::frame::ViewImageSource description;
  description.set_orientation(orientation);
  return description;
}

TEST(SfmImageReaderTest, ReadsAnImageOfTheStoreByItsName) {
  const std::shared_ptr<cache::ViewImageCache> store = std::make_shared<cache::ViewImageCache>();
  SfmImages images;
  images.set_view_image_cache(store);
  images.set_stored_images({{"a.jpg", store->Adopt(WideImage(30), OrientedAs(1))}});
  const std::shared_ptr<const domain::frame::RgbImage> read = SfmImageReader::Run(images, "a.jpg");
  ASSERT_NE(read, nullptr);
  EXPECT_EQ(read->width(), 6);
  EXPECT_EQ(read->pixels()[0], 30);
}

TEST(SfmImageReaderTest, TurnsAnImageUprightByItsOrientation) {
  const std::shared_ptr<cache::ViewImageCache> store = std::make_shared<cache::ViewImageCache>();
  SfmImages images;
  images.set_view_image_cache(store);
  images.set_stored_images({{"a.jpg", store->Adopt(WideImage(30), OrientedAs(6))}});
  const std::shared_ptr<const domain::frame::RgbImage> read = SfmImageReader::Run(images, "a.jpg");
  ASSERT_NE(read, nullptr);
  EXPECT_EQ(read->width(), 2);
  EXPECT_EQ(read->height(), 6);
}

TEST(SfmImageReaderTest, AnUnknownNameOrAMissingStoreReadsNothing) {
  const std::shared_ptr<cache::ViewImageCache> store = std::make_shared<cache::ViewImageCache>();
  SfmImages images;
  images.set_stored_images({{"a.jpg", store->Adopt(WideImage(30), OrientedAs(1))}});
  EXPECT_EQ(SfmImageReader::Run(images, "a.jpg"), nullptr) << "no store to read from";
  images.set_view_image_cache(store);
  EXPECT_EQ(SfmImageReader::Run(images, "b.jpg"), nullptr);
}

}  // namespace phase::core::module
