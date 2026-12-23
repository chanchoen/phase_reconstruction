#include "core/io/pose_model/pose_model_reader.h"

#include <system_error>

#include "core/io/pose_model/parsed_pose_model_sparse_model_converter.h"
#include "core/io/pose_model/pose_model_binary_reader.h"
#include "core/io/pose_model/pose_model_format_constants.h"
#include "core/io/pose_model/pose_model_text_reader.h"

namespace phase::core::io {

std::shared_ptr<domain::frame::SparseModel> PoseModelReader::Run(
    const std::filesystem::path& directory) {
  std::optional<ParsedPoseModel> parsed = ReadModel(directory);
  if (!parsed) {
    return nullptr;
  }
  return ParsedPoseModelSparseModelConverter::Run(&*parsed);
}

std::optional<ParsedPoseModel> PoseModelReader::ReadModel(const std::filesystem::path& directory) {
  if (HasModelFiles(directory, PoseModelFormatConstants::kBinaryFiles_)) {
    return PoseModelBinaryReader::Run(directory);
  }
  if (HasModelFiles(directory, PoseModelFormatConstants::kTextFiles_)) {
    return PoseModelTextReader::Run(directory);
  }
  return std::nullopt;
}

bool PoseModelReader::HasModelFiles(const std::filesystem::path& directory,
                                    const std::array<std::string_view, 3>& file_names) {
  std::error_code error;
  for (const auto& file_name : file_names) {
    if (!std::filesystem::is_regular_file(directory / file_name, error)) {
      return false;
    }
  }
  return true;
}

}  // namespace phase::core::io
