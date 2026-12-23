#ifndef CORE_MODULE_INPUT_STORED_MASK_FOLDER_READER_H_
#define CORE_MODULE_INPUT_STORED_MASK_FOLDER_READER_H_

#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/ports/common/progress_reporter.h"
#include "domain/frame/view_image_source.h"

namespace phase::core::module {

class StoredMaskFolder {
 public:
  const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources() const;
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources();
  void set_sources(
      const std::vector<std::shared_ptr<const domain::frame::ViewImageSource>>& sources);
  std::size_t mask_count() const;
  void set_mask_count(std::size_t mask_count);
  bool is_stopped() const;
  void set_is_stopped(bool is_stopped);

 private:
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> sources_;
  std::size_t mask_count_ = 0;
  bool is_stopped_ = false;
};

class StoredMaskFolderReader {
 public:
  static StoredMaskFolder Run(const std::filesystem::path& mask_directory,
                              const std::vector<std::string>& image_names,
                              cache::ViewImageCache& view_image_cache,
                              std::shared_ptr<ports::ProgressReporter> progress,
                              std::stop_token stop_token);

 private:
  static std::optional<std::filesystem::path> MaskFile(const std::filesystem::path& directory,
                                                       const std::string& name);
  static std::shared_ptr<const domain::frame::ViewImageSource> ReadOne(
      const std::filesystem::path& path, cache::ViewImageCache& view_image_cache);

  static constexpr std::size_t kChunkSize_ = 16;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_INPUT_STORED_MASK_FOLDER_READER_H_
