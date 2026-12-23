#ifndef APPS_LIBRARY_DECODE_IMAGES_USE_CASE_H_
#define APPS_LIBRARY_DECODE_IMAGES_USE_CASE_H_

#include <cstddef>
#include <memory>
#include <optional>
#include <stop_token>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/ports/common/progress_reporter.h"
#include "domain/frame/capture_set.h"
#include "domain/frame/view_image_source.h"
#include "phase/image_sequence.h"

namespace phase::apps::library {

class DecodeImagesUseCase {
 public:
  static std::optional<domain::frame::CaptureSet> Run(
      const ImageSequence& images, core::cache::ViewImageCache& view_image_cache,
      std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token);

 private:
  static void ValidateNames(const ImageSequence& images);
  static std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> DecodeSources(
      const ImageSequence& images, core::cache::ViewImageCache& view_image_cache,
      std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token);
  static std::shared_ptr<const domain::frame::ViewImageSource> DecodeSource(
      const ImageSequence& images, std::size_t index,
      core::cache::ViewImageCache& view_image_cache);
  static domain::frame::CaptureSet CalculateCaptureSet(
      const ImageSequence& images,
      const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_DECODE_IMAGES_USE_CASE_H_
