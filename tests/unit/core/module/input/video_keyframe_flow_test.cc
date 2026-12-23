#include "core/module/input/video_keyframe_flow.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <stop_token>
#include <string>
#include <utility>
#include <vector>

#include "domain/frame/stored_image_size_policy.h"
#include "test_support/fixed_video_frame_stream.h"
#include "test_support/keyframe_selection_test_support.h"
#include "test_support/recording_progress_reporter.h"

namespace phase::core::module {

using geometry::test_support::MakeCheckerboard;
using geometry::test_support::ToRgbImage;
using ::phase::test_support::FixedVideoFrameStream;
using ::phase::test_support::RecordingProgressReporter;

class FakeVideoFrameDecoder final : public ports::VideoFrameDecoder {
 public:
  explicit FakeVideoFrameDecoder(int frame_count) : frame_count_(frame_count) {}

  domain::capability::CapabilityProbe ProbeCapability() override {
    domain::capability::CapabilityProbe probe;
    probe.set_id(domain::capability::CapabilityProbe::kFfmpeg_);
    return probe;
  }

  std::unique_ptr<ports::VideoFrameStream> Open(
      const std::filesystem::path&, const ports::VideoDecodingOptions& options) override {
    opened_long_side = options.max_long_side();
    std::vector<domain::frame::SourceFrame> frames;
    domain::frame::CaptureSet decoded;
    for (int index = 0; index < frame_count_; ++index) {
      decoded.timestamps().push_back(static_cast<double>(index));
      decoded.source_frame_indices().push_back(index);
      domain::frame::SourceFrame frame;
      frame.set_index(index);
      frame.set_timestamp(static_cast<double>(index));
      frame.set_source_width(3840);
      frame.set_source_height(3840);
      frame.set_image(std::make_shared<const domain::frame::RgbImage>(
          ToRgbImage(MakeCheckerboard(16, 16, 2, index))));
      frames.push_back(std::move(frame));
    }
    return std::make_unique<FixedVideoFrameStream>(std::move(frames), std::move(decoded));
  }
  std::string ToolVersion() override { return "fake"; }

  int opened_long_side = -1;

 private:
  int frame_count_ = 0;
};

TEST(VideoKeyframeFlow, StoresEveryDecodedFrameWhenNoKeyframesAreSelected) {
  FakeVideoFrameDecoder decoder(3);
  cache::ViewImageCache store;
  VideoKeyframeRequest request;
  request.set_selects_keyframes(false);
  const VideoKeyframeResult result = VideoKeyframeFlow::Run(decoder, store, request);
  EXPECT_FALSE(result.is_stopped());
  EXPECT_EQ(result.decoded().timestamps().size(), 3u);
  ASSERT_EQ(result.decoded_sources().size(), 3u);
  EXPECT_NE(store.Read(result.decoded_sources()[2]), nullptr);
  EXPECT_FALSE(result.keyframes().has_value());
  EXPECT_EQ(store.Read(result.decoded_sources()[0])->pixels(),
            ToRgbImage(MakeCheckerboard(16, 16, 2, 0)).pixels())
      << "the frames are kept in the order of the video";
}

TEST(VideoKeyframeFlow, DecodesNoLargerThanAStoredImageAndRemembersTheSizeInTheVideo) {
  FakeVideoFrameDecoder decoder(4);
  cache::ViewImageCache store;
  VideoKeyframeRequest request;
  const VideoKeyframeResult keyframes = VideoKeyframeFlow::Run(decoder, store, request);
  EXPECT_EQ(decoder.opened_long_side, domain::frame::StoredImageSizePolicy::kMaxLongSide_)
      << "0 asks for the video's size";
  ASSERT_FALSE(keyframes.keyframes()->keyframes().empty());
  EXPECT_EQ(keyframes.keyframes()->keyframes()[0].image_source()->decoded_width(), 3840);
  EXPECT_EQ(keyframes.keyframes()->keyframes()[0].image_source()->width(), 16);

  request.set_selects_keyframes(false);
  request.decoding().set_max_long_side(4096);
  const VideoKeyframeResult every = VideoKeyframeFlow::Run(decoder, store, request);
  EXPECT_EQ(decoder.opened_long_side, domain::frame::StoredImageSizePolicy::kMaxLongSide_);
  EXPECT_EQ(every.decoded_sources()[0]->decoded_height(), 3840);
  request.decoding().set_max_long_side(640);
  VideoKeyframeFlow::Run(decoder, store, request);
  EXPECT_EQ(decoder.opened_long_side, 640);
}

TEST(VideoKeyframeFlow, StoresOnlyTheSelectedKeyframes) {
  FakeVideoFrameDecoder decoder(4);
  cache::ViewImageCache store;
  const VideoKeyframeResult result = VideoKeyframeFlow::Run(decoder, store, VideoKeyframeRequest());
  EXPECT_FALSE(result.is_stopped());
  ASSERT_TRUE(result.keyframes().has_value());
  ASSERT_FALSE(result.keyframes()->keyframes().empty());
  EXPECT_EQ(store.entry_count(), result.keyframes()->keyframes().size())
      << "frames not chosen as keyframes are never kept";
  for (const domain::frame::Keyframe& keyframe : result.keyframes()->keyframes()) {
    EXPECT_NE(store.Read(keyframe.image_source()), nullptr);
  }
  EXPECT_TRUE(result.decoded_sources().empty());
}

TEST(VideoKeyframeFlow, AStopEndsTheFlowWithoutReportingCompletion) {
  FakeVideoFrameDecoder decoder(2);
  cache::ViewImageCache store;
  std::stop_source stop;
  stop.request_stop();
  const std::shared_ptr<RecordingProgressReporter> progress =
      std::make_shared<RecordingProgressReporter>();
  const VideoKeyframeResult result =
      VideoKeyframeFlow::Run(decoder, store, VideoKeyframeRequest(), stop.get_token(), progress);
  EXPECT_TRUE(result.is_stopped());
  EXPECT_TRUE(progress->fractions().empty());
}

TEST(VideoKeyframeFlow, ReportsCompletionOnceTheFramesAreKept) {
  FakeVideoFrameDecoder decoder(4);
  cache::ViewImageCache store;
  const std::shared_ptr<RecordingProgressReporter> progress =
      std::make_shared<RecordingProgressReporter>();
  VideoKeyframeFlow::Run(decoder, store, VideoKeyframeRequest(), std::stop_token(), progress);
  EXPECT_EQ(progress->fractions(), std::vector<float>{1.0f});
}

}  // namespace phase::core::module
