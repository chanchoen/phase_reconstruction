#ifndef APPS_CLI_CAPTURE_FILES_H_
#define APPS_CLI_CAPTURE_FILES_H_

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "apps/cli/cli_options.h"
#include "core/module/reconstruction/pose_solve/sfm_image_reader.h"
#include "domain/frame/capture_set.h"

namespace phase::apps::cli {

// The capture keeps the input order and timing. The name index refers to the same cache entries.
class CaptureFiles {
 public:
  static domain::frame::CaptureSet Read(const CliOptions& options,
                                        core::cache::ViewImageCache& cache);
  static domain::frame::CaptureSet ReadRegistered(const std::filesystem::path& directory,
                                                  const domain::frame::SparseModel& model,
                                                  core::cache::ViewImageCache& cache);
  static core::module::SfmImages Index(const domain::frame::CaptureSet& frames,
                                       std::shared_ptr<core::cache::ViewImageCache> cache);
  static void WriteDatasetImages(const core::module::SfmImages& images,
                                 const std::filesystem::path& directory,
                                 std::vector<std::string>& names);
  static void WriteFrames(const core::module::SfmImages& images,
                          const std::filesystem::path& directory);
  static std::filesystem::path FrameDirectory(const CliOptions& options,
                                              const std::filesystem::path& directory);
};

}  // namespace phase::apps::cli

#endif  // APPS_CLI_CAPTURE_FILES_H_
