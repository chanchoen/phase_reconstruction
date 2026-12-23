#include "core/io/pose_model/pose_model_file_finder.h"

#include <array>
#include <string_view>
#include <system_error>

#include "core/io/pose_model/pose_model_format_constants.h"

namespace phase::core::io {

bool PoseModelFileFinder::HasModel(const std::filesystem::path& directory) {
  std::error_code error;
  return std::filesystem::is_regular_file(directory / PoseModelFormatConstants::kCamerasBinaryFile_,
                                          error) ||
         std::filesystem::is_regular_file(directory / PoseModelFormatConstants::kCamerasTextFile_,
                                          error);
}

std::vector<std::filesystem::path> PoseModelFileFinder::Files(
    const std::filesystem::path& directory) {
  std::vector<std::filesystem::path> files;
  AppendExistingFiles(directory, PoseModelFormatConstants::kBinaryFiles_, &files);
  AppendExistingFiles(directory, PoseModelFormatConstants::kTextFiles_, &files);
  return files;
}

void PoseModelFileFinder::AppendExistingFiles(const std::filesystem::path& directory,
                                              const std::array<std::string_view, 3>& file_names,
                                              std::vector<std::filesystem::path>* files) {
  std::error_code error;
  for (const auto& file_name : file_names) {
    if (std::filesystem::is_regular_file(directory / file_name, error)) {
      files->push_back(directory / file_name);
    }
  }
}

}  // namespace phase::core::io
