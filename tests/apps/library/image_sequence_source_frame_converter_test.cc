#include "apps/library/image_sequence_source_frame_converter.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <stdexcept>

#include "tests/apps/library/point_cloud_reconstruction_test_support.h"

namespace phase::apps::library {

TEST(ImageSequenceSourceFrameConverterTest, ReducesTheImageAndKeepsTheSizeItWasDecodedWith) {
  const test_support::FakeImageSequence images(
      {"a", "b"}, [](std::size_t) { return test_support::MakeGrayImage(1600, 800); });
  const std::optional<domain::frame::SourceFrame> frame =
      ImageSequenceSourceFrameConverter::Run(images, 1);
  ASSERT_TRUE(frame.has_value());
  EXPECT_EQ(frame->index(), 1);
  EXPECT_EQ(frame->source_width(), 1600);
  EXPECT_EQ(frame->source_height(), 800);
  ASSERT_NE(frame->image(), nullptr);
  EXPECT_EQ(frame->image()->width(), 800);
  EXPECT_EQ(frame->image()->height(), 400);
}

TEST(ImageSequenceSourceFrameConverterTest, GivesNothingForAnImageThatCannotBeDecoded) {
  const test_support::FakeImageSequence images(
      {"a", "b", "c", "d"}, [](std::size_t index) -> std::optional<DecodedImage> {
        DecodedImage image = test_support::MakeGrayImage(32, 16);
        switch (index) {
          case 0:
            return std::nullopt;
          case 1:
            image.pixels().resize(32 * 16);
            return image;
          case 2:
            return test_support::MakeGrayImage(0, 0);
          default:
            throw std::runtime_error("The decoder failed.");
        }
      });
  for (std::size_t index = 0; index < images.size(); ++index) {
    EXPECT_FALSE(ImageSequenceSourceFrameConverter::Run(images, index).has_value()) << index;
  }
}

}  // namespace phase::apps::library
