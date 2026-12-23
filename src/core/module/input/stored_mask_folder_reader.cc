#include "core/module/input/stored_mask_folder_reader.h"

#include <algorithm>
#include <system_error>
#include <utility>

#include "core/geometry/image/rgb_image_downsample_calculator_with_area_average.h"
#include "core/io/image/image_reader.h"
#include "core/io/path/text_path_converter.h"
#include "core/module/input/stored_image_folder_reader.h"
#include "domain/frame/stored_image_size_policy.h"
#include "wrapped_external/tbb_include.h"

namespace phase::core::module {

const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>&
StoredMaskFolder::sources() const {
  return sources_;
}

std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& StoredMaskFolder::sources() {
  return sources_;
}

void StoredMaskFolder::set_sources(
    const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources) {
  sources_ = sources;
}

std::size_t StoredMaskFolder::mask_count() const {
  return mask_count_;
}

void StoredMaskFolder::set_mask_count(std::size_t mask_count) {
  mask_count_ = mask_count;
}

bool StoredMaskFolder::is_stopped() const {
  return is_stopped_;
}

void StoredMaskFolder::set_is_stopped(bool is_stopped) {
  is_stopped_ = is_stopped;
}

StoredMaskFolder StoredMaskFolderReader::Run(const std::filesystem::path& mask_directory,
                                             const std::vector<std::string>& image_names,
                                             cache::ViewImageCache& view_image_cache,
                                             std::shared_ptr<ports::ProgressReporter> progress,
                                             std::stop_token stop_token) {
  StoredMaskFolder folder;
  folder.sources().resize(image_names.size());
  progress->Report(0.0f);
  for (std::size_t first = 0; first < image_names.size() && !stop_token.stop_requested();
       first += kChunkSize_) {
    const std::size_t end = std::min(image_names.size(), first + kChunkSize_);
    tbb::parallel_for(
        first, end, [&mask_directory, &image_names, &view_image_cache, &folder](std::size_t index) {
          const std::optional<std::filesystem::path> file =
              MaskFile(mask_directory, image_names[index]);
          if (file.has_value()) {
            folder.sources()[index] = ReadOne(*file, view_image_cache);
          }
        });
    progress->ReportSteps(end, image_names.size());
  }
  folder.set_is_stopped(stop_token.stop_requested());
  folder.set_mask_count(static_cast<std::size_t>(
      std::count_if(folder.sources().begin(), folder.sources().end(),
                    [](const std::shared_ptr<const domain::frame::ViewImageSource>& source) {
                      return source != nullptr;
                    })));
  return folder;
}

std::optional<std::filesystem::path> StoredMaskFolderReader::MaskFile(
    const std::filesystem::path& directory, const std::string& name) {
  const std::filesystem::path relative = io::TextPathConverter::Run(name);
  if (name.empty() || relative.has_root_name() || relative.has_root_directory()) {
    return std::nullopt;
  }
  for (const auto& component : relative) {
    if (component == "..") {
      return std::nullopt;
    }
  }
  std::filesystem::path stem_png = relative;
  stem_png.replace_extension(".png");
  std::filesystem::path name_png = relative;
  name_png += ".png";
  for (const auto& candidate : {stem_png, name_png, relative}) {
    std::error_code error;
    if (std::filesystem::is_regular_file(directory / candidate, error)) {
      return directory / candidate;
    }
  }
  return std::nullopt;
}

std::shared_ptr<const domain::frame::ViewImageSource> StoredMaskFolderReader::ReadOne(
    const std::filesystem::path& path, cache::ViewImageCache& view_image_cache) {
  std::shared_ptr<const domain::frame::RgbImage> decoded = io::ImageReader::Run(path);
  if (decoded == nullptr || !decoded->IsValid()) {
    return nullptr;
  }
  domain::frame::ViewImageSource description;
  description.set_decoded_width(decoded->width());
  description.set_decoded_height(decoded->height());
  std::shared_ptr<const domain::frame::RgbImage> stored =
      geometry::RgbImageDownsampleCalculatorWithAreaAverage::Run(
          std::move(decoded), domain::frame::StoredImageSizePolicy::kMaxLongSide_);
  return view_image_cache.Adopt(std::move(stored), std::move(description));
}

}  // namespace phase::core::module
