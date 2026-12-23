#include "core/module/input/video_keyframe_capture_set_converter.h"

#include <iomanip>
#include <sstream>
#include <utility>
#include <vector>

namespace phase::core::module {

std::shared_ptr<domain::frame::CaptureSet> VideoKeyframeCaptureSetConverter::Run(
    const VideoKeyframeResult& result) {
  std::shared_ptr<domain::frame::CaptureSet> frames = std::make_shared<domain::frame::CaptureSet>();
  frames->set_width(result.decoded().width());
  frames->set_height(result.decoded().height());
  frames->set_frame_rate(result.decoded().frame_rate());
  if (result.keyframes().has_value()) {
    for (const auto& keyframe : result.keyframes()->keyframes()) {
      AddFrame(static_cast<std::size_t>(keyframe.record().index()), keyframe.image_source(),
               result.decoded(), frames.get());
    }
    return frames;
  }
  for (std::size_t position = 0; position < result.decoded_sources().size(); ++position) {
    AddFrame(position, result.decoded_sources()[position], result.decoded(), frames.get());
  }
  return frames;
}

void VideoKeyframeCaptureSetConverter::AddFrame(
    std::size_t position, std::shared_ptr<const domain::frame::ViewImageSource> source,
    const domain::frame::CaptureSet& decoded, domain::frame::CaptureSet* frames) {
  const std::vector<std::int64_t>& indices = decoded.source_frame_indices();
  const std::int64_t source_index =
      position < indices.size() ? indices[position] : static_cast<std::int64_t>(position);
  frames->image_names().push_back(CalculateFrameName(source_index));
  frames->views().emplace_back();
  frames->views().back().image().set_width(source->width());
  frames->views().back().image().set_height(source->height());
  frames->views().back().image().set_source(std::move(source));
  frames->timestamps().push_back(
      position < decoded.timestamps().size() ? decoded.timestamps()[position] : 0.0);
  frames->source_frame_indices().push_back(source_index);
}

std::string VideoKeyframeCaptureSetConverter::CalculateFrameName(std::int64_t source_frame_index) {
  std::ostringstream name;
  name << kFrameNamePrefix_ << std::setw(kFrameNameDigits_) << std::setfill('0')
       << source_frame_index << ".jpg";
  return name.str();
}

}  // namespace phase::core::module
