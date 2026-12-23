#ifndef TEST_UNIT_TEST_SUPPORT_FIXED_VIDEO_FRAME_STREAM_H_
#define TEST_UNIT_TEST_SUPPORT_FIXED_VIDEO_FRAME_STREAM_H_

#include <cstddef>
#include <optional>
#include <stop_token>
#include <utility>
#include <vector>

#include "core/ports/input/video_frame_stream.h"

namespace phase::test_support {

class FixedVideoFrameStream final : public core::ports::VideoFrameStream {
 public:
  explicit FixedVideoFrameStream(std::vector<domain::frame::SourceFrame> frames,
                                 domain::frame::CaptureSet decoded = {})
      : frames_(std::move(frames)), decoded_(std::move(decoded)) {}

  std::optional<domain::frame::SourceFrame> Next(std::stop_token stop_token) override {
    if (stop_token.stop_requested() || next_ >= frames_.size()) {
      return std::nullopt;
    }
    return frames_[next_++];
  }

  domain::frame::CaptureSet Decoded() const override { return decoded_; }

 private:
  std::vector<domain::frame::SourceFrame> frames_;
  domain::frame::CaptureSet decoded_;
  std::size_t next_ = 0;
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_FIXED_VIDEO_FRAME_STREAM_H_
