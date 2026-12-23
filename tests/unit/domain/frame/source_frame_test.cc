#include "domain/frame/source_frame.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <limits>
#include <memory>

#include "domain/frame/rgb_image.h"

namespace phase::domain::frame {

TEST(SourceFrameTest, StartsAtTheFirstFrameWithoutAnImage) {
  const SourceFrame frame;
  EXPECT_EQ(frame.index(), 0);
  EXPECT_DOUBLE_EQ(frame.timestamp(), 0.0);
  EXPECT_EQ(frame.image(), nullptr);
  EXPECT_TRUE(frame.source_path().empty());
}

TEST(SourceFrameTest, KeepsTheFieldsItIsGiven) {
  const std::shared_ptr<const RgbImage> image = std::make_shared<const RgbImage>();
  SourceFrame frame;
  frame.set_index(5);
  frame.set_timestamp(0.2);
  frame.set_image(image);
  frame.set_source_path("video.mp4");
  frame.set_source_width(3840);
  frame.set_source_height(2160);
  EXPECT_EQ(frame.index(), 5);
  EXPECT_DOUBLE_EQ(frame.timestamp(), 0.2);
  EXPECT_EQ(frame.image(), image);
  EXPECT_EQ(frame.source_path(), std::filesystem::path("video.mp4"));
  EXPECT_EQ(frame.source_width(), 3840);
  EXPECT_EQ(frame.source_height(), 2160);
}

TEST(SourceFrameTest, AMissingImageIsValidButABrokenOneIsNot) {
  SourceFrame frame;
  EXPECT_TRUE(frame.IsValid());
  RgbImage broken;
  broken.set_width(2);
  broken.set_height(2);
  frame.set_image(std::make_shared<const RgbImage>(broken));
  EXPECT_FALSE(frame.IsValid());
  broken.pixels().resize(2 * 2 * RgbImage::kChannelCount_);
  frame.set_image(std::make_shared<const RgbImage>(broken));
  EXPECT_TRUE(frame.IsValid());
}

TEST(SourceFrameTest, RejectsANegativeIndexAndANonFiniteTimestamp) {
  SourceFrame frame;
  frame.set_index(-1);
  EXPECT_FALSE(frame.IsValid());
  frame.set_index(3);
  frame.set_timestamp(std::numeric_limits<double>::quiet_NaN());
  EXPECT_FALSE(frame.IsValid());
}

}  // namespace phase::domain::frame
