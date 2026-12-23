#ifndef CORE_IO_POSE_MODEL_POSE_MODEL_FILE_FINDER_H_
#define CORE_IO_POSE_MODEL_POSE_MODEL_FILE_FINDER_H_

#include <array>
#include <filesystem>
#include <string_view>
#include <vector>

namespace phase::core::io {

class PoseModelFileFinder {
 public:
  static bool HasModel(const std::filesystem::path& directory);
  static std::vector<std::filesystem::path> Files(const std::filesystem::path& directory);

 private:
  static void AppendExistingFiles(const std::filesystem::path& directory,
                                  const std::array<std::string_view, 3>& file_names,
                                  std::vector<std::filesystem::path>* files);
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_POSE_MODEL_FILE_FINDER_H_
