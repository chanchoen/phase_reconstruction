#include "apps/library/video_frame_stream_with_image_sequence.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <stop_token>

#include "tests/apps/library/point_cloud_reconstruction_test_support.h"

namespace phase::apps::library {

static std::optional<DecodedImage> DecodeEveryFrameButTheSecond(std::size_t index) {
  if (index == 1) {
    return std::nullopt;
  }
  return test_support::MakeGrayImage(32, 16);
}

TEST(VideoFrameStreamWithImageSequenceTest, GivesTheDecodableFramesInOrderWithTheirTimes) {
  const test_support::FakeImageSequence frames({"a", "b", "c"}, DecodeEveryFrameButTheSecond);
  VideoFrameStreamWithImageSequence stream(frames, 10.0);
  const std::optional<domain::frame::SourceFrame> first = stream.Next({});
  const std::optional<domain::frame::SourceFrame> third = stream.Next({});
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(third.has_value());
  EXPECT_EQ(first->index(), 0);
  EXPECT_DOUBLE_EQ(first->timestamp(), 0.0);
  EXPECT_EQ(third->index(), 2);
  EXPECT_DOUBLE_EQ(third->timestamp(), 0.2);
  EXPECT_FALSE(stream.Next({}).has_value());
  EXPECT_EQ(frames.decode_count(), 3u);
  EXPECT_EQ(stream.Decoded().frame_count(), 2);
  EXPECT_DOUBLE_EQ(stream.Decoded().frame_rate(), 10.0);
}

TEST(VideoFrameStreamWithImageSequenceTest, DecodesNothingWhenStopped) {
  std::stop_source stop;
  stop.request_stop();
  const test_support::FakeImageSequence frames({"a", "b"}, DecodeEveryFrameButTheSecond);
  VideoFrameStreamWithImageSequence stream(frames, 10.0);
  EXPECT_FALSE(stream.Next(stop.get_token()).has_value());
  EXPECT_EQ(frames.decode_count(), 0u);
}

}  // namespace phase::apps::library
