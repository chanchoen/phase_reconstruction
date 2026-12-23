#include "core/ports/input/video_frame_decoder.h"

namespace phase::core::ports {

double VideoDecodingOptions::frames_per_second() const {
  return frames_per_second_;
}

void VideoDecodingOptions::set_frames_per_second(double frames_per_second) {
  frames_per_second_ = frames_per_second;
}

int VideoDecodingOptions::every_nth() const {
  return every_nth_;
}

void VideoDecodingOptions::set_every_nth(int every_nth) {
  every_nth_ = every_nth;
}

int VideoDecodingOptions::max_long_side() const {
  return max_long_side_;
}

void VideoDecodingOptions::set_max_long_side(int max_long_side) {
  max_long_side_ = max_long_side;
}

}  // namespace phase::core::ports
