#ifndef CORE_IO_POSE_MODEL_POSE_MODEL_READER_H_
#define CORE_IO_POSE_MODEL_POSE_MODEL_READER_H_

#include <array>
#include <filesystem>
#include <memory>
#include <optional>
#include <string_view>

#include "core/io/pose_model/parsed_pose_model.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class PoseModelReader {
 public:
  static std::shared_ptr<domain::frame::SparseModel> Run(const std::filesystem::path& directory);

 private:
  static std::optional<ParsedPoseModel> ReadModel(const std::filesystem::path& directory);
  static bool HasModelFiles(const std::filesystem::path& directory,
                            const std::array<std::string_view, 3>& file_names);
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_POSE_MODEL_READER_H_
