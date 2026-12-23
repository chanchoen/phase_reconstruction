#ifndef CORE_MODULE_INPUT_STORED_IMAGE_FOLDER_READER_H_
#define CORE_MODULE_INPUT_STORED_IMAGE_FOLDER_READER_H_

#include <cstddef>
#include <filesystem>
#include <memory>
#include <stop_token>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/ports/common/progress_reporter.h"
#include "domain/frame/view_image_source.h"

namespace phase::core::module {

class StoredImageFolder {
 public:
  const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources() const;
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources();
  void set_sources(
      const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources);
  const std::filesystem::path& failure_path() const;
  void set_failure_path(const std::filesystem::path& failure_path);
  bool is_stopped() const;
  void set_is_stopped(bool is_stopped);

 private:
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> sources_;
  std::filesystem::path failure_path_;
  bool is_stopped_ = false;
};

class StoredImageFolderReader {
 public:
  static StoredImageFolder Run(const std::vector<std::filesystem::path>& paths,
                               cache::ViewImageCache& view_image_cache,
                               std::shared_ptr<ports::ProgressReporter> progress,
                               std::stop_token stop_token);

  static constexpr std::size_t kChunkSize_ = 16;

 private:
  static std::shared_ptr<const domain::frame::ViewImageSource> ReadOne(
      const std::filesystem::path& path, cache::ViewImageCache& view_image_cache);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_INPUT_STORED_IMAGE_FOLDER_READER_H_
