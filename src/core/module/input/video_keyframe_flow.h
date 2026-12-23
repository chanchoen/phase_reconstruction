#ifndef CORE_MODULE_INPUT_VIDEO_KEYFRAME_FLOW_H_
#define CORE_MODULE_INPUT_VIDEO_KEYFRAME_FLOW_H_

#include <filesystem>
#include <memory>
#include <optional>
#include <stop_token>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/module/input/keyframe_extractor.h"
#include "core/ports/common/null_progress_reporter.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/input/video_frame_decoder.h"
#include "core/ports/input/video_frame_stream.h"
#include "domain/frame/capture_set.h"

namespace phase::core::module {

class VideoKeyframeRequest {
 public:
  const std::filesystem::path& video_path() const;
  void set_video_path(const std::filesystem::path& video_path);
  bool selects_keyframes() const;
  void set_selects_keyframes(bool selects_keyframes);
  const ports::VideoDecodingOptions& decoding() const;
  ports::VideoDecodingOptions& decoding();
  void set_decoding(const ports::VideoDecodingOptions& decoding);
  const KeyframeExtractionOptions& keyframes() const;
  KeyframeExtractionOptions& keyframes();
  void set_keyframes(const KeyframeExtractionOptions& keyframes);

 private:
  std::filesystem::path video_path_;
  bool selects_keyframes_ = true;
  ports::VideoDecodingOptions decoding_;
  KeyframeExtractionOptions keyframes_;
};

class VideoKeyframeResult {
 public:
  const domain::frame::CaptureSet& decoded() const;
  domain::frame::CaptureSet& decoded();
  void set_decoded(const domain::frame::CaptureSet& decoded);
  const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& decoded_sources() const;
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& decoded_sources();
  void set_decoded_sources(
      const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& decoded_sources);
  const std::optional<KeyframeExtractionResult>& keyframes() const;
  std::optional<KeyframeExtractionResult>& keyframes();
  void set_keyframes(const std::optional<KeyframeExtractionResult>& keyframes);
  bool is_stopped() const;
  void set_is_stopped(bool is_stopped);

 private:
  domain::frame::CaptureSet decoded_;
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> decoded_sources_;
  std::optional<KeyframeExtractionResult> keyframes_;
  bool is_stopped_ = false;
};

class VideoKeyframeFlow {
 public:
  static VideoKeyframeResult Run(ports::VideoFrameDecoder& decoder,
                                 cache::ViewImageCache& view_image_cache,
                                 const VideoKeyframeRequest& request,
                                 std::stop_token stop_token = {},
                                 std::shared_ptr<ports::ProgressReporter> progress_reporter =
                                     std::make_shared<ports::NullProgressReporter>());

 private:
  static ports::VideoDecodingOptions LimitedToStoredSize(ports::VideoDecodingOptions decoding);
  static bool StoreFrames(ports::VideoFrameStream& stream, cache::ViewImageCache& view_image_cache,
                          std::stop_token stop_token, VideoKeyframeResult* result);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_INPUT_VIDEO_KEYFRAME_FLOW_H_
