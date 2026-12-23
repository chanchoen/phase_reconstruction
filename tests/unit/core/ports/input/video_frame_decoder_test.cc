#include "core/ports/input/video_frame_decoder.h"

#include <gtest/gtest.h>

namespace phase::core::ports {

TEST(VideoDecodingOptionsTest, StartsWithEveryFrameAtFullSize) {
  const VideoDecodingOptions options;
  EXPECT_EQ(options.frames_per_second(), 0.0);
  EXPECT_EQ(options.every_nth(), 1);
  EXPECT_EQ(options.max_long_side(), 0);
}

TEST(VideoDecodingOptionsTest, KeepsTheFieldsItIsGiven) {
  VideoDecodingOptions options;
  options.set_frames_per_second(2.5);
  options.set_every_nth(3);
  options.set_max_long_side(1600);
  EXPECT_EQ(options.frames_per_second(), 2.5);
  EXPECT_EQ(options.every_nth(), 3);
  EXPECT_EQ(options.max_long_side(), 1600);
}

}  // namespace phase::core::ports
