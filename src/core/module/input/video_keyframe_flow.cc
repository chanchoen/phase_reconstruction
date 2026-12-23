#include "core/module/input/video_keyframe_flow.h"

#include <memory>
#include <utility>

#include "core/module/input/source_frame_description_converter.h"
#include "core/module/input/stored_long_side_calculator.h"

namespace phase::core::module {

const std::filesystem::path& VideoKeyframeRequest::video_path() const {
  return video_path_;
}

void VideoKeyframeRequest::set_video_path(const std::filesystem::path& video_path) {
  video_path_ = video_path;
}

bool VideoKeyframeRequest::selects_keyframes() const {
  return selects_keyframes_;
}

void VideoKeyframeRequest::set_selects_keyframes(bool selects_keyframes) {
  selects_keyframes_ = selects_keyframes;
}

const ports::VideoDecodingOptions& VideoKeyframeRequest::decoding() const {
  return decoding_;
}

ports::VideoDecodingOptions& VideoKeyframeRequest::decoding() {
  return decoding_;
}

void VideoKeyframeRequest::set_decoding(const ports::VideoDecodingOptions& decoding) {
  decoding_ = decoding;
}

const KeyframeExtractionOptions& VideoKeyframeRequest::keyframes() const {
  return keyframes_;
}

KeyframeExtractionOptions& VideoKeyframeRequest::keyframes() {
  return keyframes_;
}

void VideoKeyframeRequest::set_keyframes(const KeyframeExtractionOptions& keyframes) {
  keyframes_ = keyframes;
}

const domain::frame::CaptureSet& VideoKeyframeResult::decoded() const {
  return decoded_;
}

domain::frame::CaptureSet& VideoKeyframeResult::decoded() {
  return decoded_;
}

void VideoKeyframeResult::set_decoded(const domain::frame::CaptureSet& decoded) {
  decoded_ = decoded;
}

const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>&
VideoKeyframeResult::decoded_sources() const {
  return decoded_sources_;
}

std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>&
VideoKeyframeResult::decoded_sources() {
  return decoded_sources_;
}

void VideoKeyframeResult::set_decoded_sources(
    const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& decoded_sources) {
  decoded_sources_ = decoded_sources;
}

const std::optional<KeyframeExtractionResult>& VideoKeyframeResult::keyframes() const {
  return keyframes_;
}

std::optional<KeyframeExtractionResult>& VideoKeyframeResult::keyframes() {
  return keyframes_;
}

void VideoKeyframeResult::set_keyframes(const std::optional<KeyframeExtractionResult>& keyframes) {
  keyframes_ = keyframes;
}

bool VideoKeyframeResult::is_stopped() const {
  return is_stopped_;
}

void VideoKeyframeResult::set_is_stopped(bool is_stopped) {
  is_stopped_ = is_stopped;
}

VideoKeyframeResult VideoKeyframeFlow::Run(
    ports::VideoFrameDecoder& decoder, cache::ViewImageCache& view_image_cache,
    const VideoKeyframeRequest& request, std::stop_token stop_token,
    std::shared_ptr<ports::ProgressReporter> progress_reporter) {
  VideoKeyframeResult result;
  const std::unique_ptr<ports::VideoFrameStream> stream =
      decoder.Open(request.video_path(), LimitedToStoredSize(request.decoding()));
  bool is_stored = true;
  if (request.selects_keyframes()) {
    result.keyframes() =
        KeyframeExtractor::Run(*stream, view_image_cache, request.keyframes(), stop_token);
  } else {
    is_stored = StoreFrames(*stream, view_image_cache, stop_token, &result);
  }
  result.decoded() = stream->Decoded();
  result.set_is_stopped(stop_token.stop_requested() || !is_stored);
  if (!result.is_stopped()) {
    progress_reporter->Report(1.0f);
  }
  return result;
}

ports::VideoDecodingOptions VideoKeyframeFlow::LimitedToStoredSize(
    ports::VideoDecodingOptions decoding) {
  decoding.set_max_long_side(StoredLongSideCalculator::Run(decoding.max_long_side()));
  return decoding;
}

bool VideoKeyframeFlow::StoreFrames(ports::VideoFrameStream& stream,
                                    cache::ViewImageCache& view_image_cache,
                                    std::stop_token stop_token, VideoKeyframeResult* result) {
  while (const std::optional<domain::frame::SourceFrame> frame = stream.Next(stop_token)) {
    std::shared_ptr<const domain::frame::ViewImageSource> stored =
        view_image_cache.Adopt(frame->image(), SourceFrameDescriptionConverter::Run(*frame));
    if (stored == nullptr) {
      return false;
    }
    result->decoded_sources().push_back(std::move(stored));
  }
  return true;
}

}  // namespace phase::core::module
