#include "core/module/input/video_keyframe_capture_set_converter.h"

#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "domain/frame/keyframe.h"

namespace phase::core::module {

static std::shared_ptr<const domain::frame::ViewImageSource> MakeSource(int width) {
  domain::frame::ViewImageSource source;
  source.set_width(width);
  source.set_height(8);
  return std::make_shared<const domain::frame::ViewImageSource>(source);
}

static VideoKeyframeResult MakeDecodedResult() {
  VideoKeyframeResult result;
  result.decoded().set_frame_rate(30.0);
  result.decoded().set_timestamps({0.0, 0.1, 0.2});
  result.decoded().set_source_frame_indices({0, 3, 6});
  return result;
}

TEST(VideoKeyframeCaptureSetConverterTest, NamesEveryDecodedFrameByItsSourceIndex) {
  VideoKeyframeResult result = MakeDecodedResult();
  result.set_decoded_sources({MakeSource(10), MakeSource(20), MakeSource(30)});
  const std::shared_ptr<domain::frame::CaptureSet> frames =
      VideoKeyframeCaptureSetConverter::Run(result);
  EXPECT_EQ(frames->source_frame_indices(), result.decoded().source_frame_indices());
  EXPECT_EQ(frames->timestamps(), result.decoded().timestamps());
  EXPECT_EQ(frames->ImageSources(), result.decoded_sources());
  ASSERT_EQ(frames->image_names().size(), 3u);
  EXPECT_EQ(frames->image_names()[2], "frame_000006.jpg");
}

TEST(VideoKeyframeCaptureSetConverterTest, KeepsOnlyTheSelectedKeyframes) {
  VideoKeyframeResult result = MakeDecodedResult();
  domain::frame::Keyframe keyframe;
  keyframe.record().set_index(1);
  keyframe.set_image_source(MakeSource(20));
  result.set_keyframes(KeyframeExtractionResult());
  result.keyframes()->keyframes().push_back(keyframe);
  const std::shared_ptr<domain::frame::CaptureSet> frames =
      VideoKeyframeCaptureSetConverter::Run(result);
  ASSERT_EQ(frames->image_names().size(), 1u);
  EXPECT_EQ(frames->image_names()[0], "frame_000003.jpg");
  EXPECT_DOUBLE_EQ(frames->timestamps()[0], 0.1);
  EXPECT_EQ(frames->views()[0].image().width(), 20);
}

}  // namespace phase::core::module
