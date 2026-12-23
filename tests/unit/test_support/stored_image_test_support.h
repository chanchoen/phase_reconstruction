#ifndef TEST_UNIT_TEST_SUPPORT_STORED_IMAGE_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_STORED_IMAGE_TEST_SUPPORT_H_

#include <cstddef>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/io/path/path_text_converter.h"
#include "core/io/path/relative_path_calculator.h"
#include "core/module/input/stored_image_folder_reader.h"
#include "core/module/input/stored_mask_folder_reader.h"
#include "core/ports/common/null_progress_reporter.h"
#include "domain/frame/capture_set.h"
#include "domain/frame/view_image_source.h"

namespace phase::test_support {

using StoredImages = std::map<std::string, std::shared_ptr<const domain::frame::ViewImageSource>>;

inline std::shared_ptr<const domain::frame::ViewImageSource> StoreImageFile(
    const std::filesystem::path& path, core::cache::ViewImageCache& cache) {
  const core::module::StoredImageFolder stored = core::module::StoredImageFolderReader::Run(
      {path}, cache, std::make_shared<core::ports::NullProgressReporter>(), {});
  return stored.sources().empty() ? nullptr : stored.sources().front();
}

inline StoredImages StoreImageFolder(const std::filesystem::path& directory,
                                     core::cache::ViewImageCache& cache) {
  StoredImages stored;
  std::error_code error;
  if (!std::filesystem::is_directory(directory, error)) {
    return stored;
  }
  for (const auto& entry : std::filesystem::recursive_directory_iterator(directory)) {
    const std::string extension = core::io::PathTextConverter::Run(entry.path().extension());
    if (!entry.is_regular_file() ||
        (extension != ".png" && extension != ".jpg" && extension != ".jpeg")) {
      continue;
    }
    const std::optional<std::string> name =
        core::io::RelativePathCalculator::Run(entry.path(), directory);
    if (name.has_value()) {
      stored[*name] = StoreImageFile(entry.path(), cache);
    }
  }
  return stored;
}

inline StoredImages StoreMaskFolder(const std::filesystem::path& directory,
                                    const std::vector<std::string>& image_names,
                                    core::cache::ViewImageCache& cache) {
  const core::module::StoredMaskFolder masks = core::module::StoredMaskFolderReader::Run(
      directory, image_names, cache, std::make_shared<core::ports::NullProgressReporter>(), {});
  StoredImages stored;
  for (std::size_t index = 0; index < image_names.size(); ++index) {
    if (masks.sources()[index] != nullptr) {
      stored[image_names[index]] = masks.sources()[index];
    }
  }
  return stored;
}

inline std::shared_ptr<domain::frame::CaptureSet> StoredFrames(
    const std::filesystem::path& directory, core::cache::ViewImageCache& cache) {
  std::shared_ptr<domain::frame::CaptureSet> frames = std::make_shared<domain::frame::CaptureSet>();
  for (const auto& [name, source] : StoreImageFolder(directory, cache)) {
    frames->image_names().push_back(name);
    frames->views().emplace_back();
    frames->views().back().image().set_width(source->width());
    frames->views().back().image().set_height(source->height());
    frames->views().back().image().set_source(source);
  }
  return frames;
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_STORED_IMAGE_TEST_SUPPORT_H_
