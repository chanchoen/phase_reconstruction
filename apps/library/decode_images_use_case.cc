#include "apps/library/decode_images_use_case.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

#include "apps/library/image_sequence_source_frame_converter.h"
#include "core/io/path/text_path_converter.h"
#include "core/module/input/source_frame_description_converter.h"
#include "core/module/input/stored_image_folder_reader.h"
#include "domain/frame/source_frame.h"
#include "wrapped_external/tbb_include.h"

namespace phase::apps::library {

std::optional<domain::frame::CaptureSet> DecodeImagesUseCase::Run(
    const ImageSequence& images, core::cache::ViewImageCache& view_image_cache,
    std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token) {
  ValidateNames(images);
  const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> sources =
      DecodeSources(images, view_image_cache, std::move(progress), stop_token);
  if (stop_token.stop_requested()) {
    return std::nullopt;
  }
  return CalculateCaptureSet(images, sources);
}

void DecodeImagesUseCase::ValidateNames(const ImageSequence& images) {
  for (std::size_t index = 0; index < images.size(); ++index) {
    try {
      core::io::TextPathConverter::Run(images.Name(index));
    } catch (const std::invalid_argument&) {
      throw std::runtime_error("The name of the image at index " + std::to_string(index) +
                               " is not valid UTF-8.");
    }
  }
}

std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>
DecodeImagesUseCase::DecodeSources(const ImageSequence& images,
                                   core::cache::ViewImageCache& view_image_cache,
                                   std::shared_ptr<core::ports::ProgressReporter> progress,
                                   std::stop_token stop_token) {
  const std::size_t count = images.size();
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> sources(count);
  progress->Report(0.0f);
  for (std::size_t first = 0; first < count && !stop_token.stop_requested();
       first += core::module::StoredImageFolderReader::kChunkSize_) {
    const std::size_t end =
        std::min(count, first + core::module::StoredImageFolderReader::kChunkSize_);
    tbb::parallel_for(first, end, [&images, &view_image_cache, &sources](std::size_t index) {
      sources[index] = DecodeSource(images, index, view_image_cache);
    });
    progress->ReportSteps(end, count);
  }
  return sources;
}

std::shared_ptr<const domain::frame::ViewImageSource> DecodeImagesUseCase::DecodeSource(
    const ImageSequence& images, std::size_t index, core::cache::ViewImageCache& view_image_cache) {
  const std::optional<domain::frame::SourceFrame> frame =
      ImageSequenceSourceFrameConverter::Run(images, index);
  if (!frame.has_value()) {
    return nullptr;
  }
  return view_image_cache.Adopt(frame->image(),
                                core::module::SourceFrameDescriptionConverter::Run(*frame));
}

domain::frame::CaptureSet DecodeImagesUseCase::CalculateCaptureSet(
    const ImageSequence& images,
    const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources) {
  domain::frame::CaptureSet frames;
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> decoded_sources;
  for (std::size_t index = 0; index < sources.size(); ++index) {
    if (sources[index] == nullptr) {
      continue;
    }
    frames.image_names().push_back(std::to_string(index) + "_" + images.Name(index));
    decoded_sources.push_back(sources[index]);
  }
  frames.SetImageSources(decoded_sources);
  return frames;
}

}  // namespace phase::apps::library
