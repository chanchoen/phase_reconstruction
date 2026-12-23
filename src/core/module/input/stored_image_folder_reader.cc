#include "core/module/input/stored_image_folder_reader.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "core/geometry/image/rgb_image_downsample_calculator_with_area_average.h"
#include "core/io/image/exif_orientation_reader.h"
#include "core/io/image/image_reader.h"
#include "domain/frame/stored_image_size_policy.h"
#include "wrapped_external/tbb_include.h"

namespace phase::core::module {

const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>&
StoredImageFolder::sources() const {
  return sources_;
}

std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& StoredImageFolder::sources() {
  return sources_;
}

void StoredImageFolder::set_sources(
    const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources) {
  sources_ = sources;
}

const std::filesystem::path& StoredImageFolder::failure_path() const {
  return failure_path_;
}

void StoredImageFolder::set_failure_path(const std::filesystem::path& failure_path) {
  failure_path_ = failure_path;
}

bool StoredImageFolder::is_stopped() const {
  return is_stopped_;
}

void StoredImageFolder::set_is_stopped(bool is_stopped) {
  is_stopped_ = is_stopped;
}

StoredImageFolder StoredImageFolderReader::Run(const std::vector<std::filesystem::path>& paths,
                                               cache::ViewImageCache& view_image_cache,
                                               std::shared_ptr<ports::ProgressReporter> progress,
                                               std::stop_token stop_token) {
  StoredImageFolder folder;
  folder.sources().resize(paths.size());
  progress->Report(0.0f);
  for (std::size_t first = 0; first < paths.size() && !stop_token.stop_requested();
       first += kChunkSize_) {
    const std::size_t end = std::min(paths.size(), first + kChunkSize_);
    tbb::parallel_for(first, end, [&paths, &view_image_cache, &folder](std::size_t index) {
      folder.sources()[index] = ReadOne(paths[index], view_image_cache);
    });
    progress->ReportSteps(end, paths.size());
  }
  if (stop_token.stop_requested()) {
    folder.set_is_stopped(true);
    return folder;
  }
  for (std::size_t index = 0; index < paths.size(); ++index) {
    if (folder.sources()[index] == nullptr) {
      folder.set_failure_path(paths[index]);
      break;
    }
  }
  return folder;
}

std::shared_ptr<const domain::frame::ViewImageSource> StoredImageFolderReader::ReadOne(
    const std::filesystem::path& path, cache::ViewImageCache& view_image_cache) {
  std::shared_ptr<const domain::frame::RgbImage> decoded = io::ImageReader::Run(path);
  if (decoded == nullptr || !decoded->IsValid()) {
    return nullptr;
  }
  domain::frame::ViewImageSource description;
  description.set_decoded_width(decoded->width());
  description.set_decoded_height(decoded->height());
  const io::ExifOrientation orientation = io::ExifOrientationReader::Run(path);
  description.set_orientation(orientation.NeedsTransform() ? orientation.value() : 1);
  std::shared_ptr<const domain::frame::RgbImage> stored =
      geometry::RgbImageDownsampleCalculatorWithAreaAverage::Run(
          std::move(decoded), domain::frame::StoredImageSizePolicy::kMaxLongSide_);
  return view_image_cache.Adopt(std::move(stored), std::move(description));
}

}  // namespace phase::core::module
