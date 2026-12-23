#ifndef CORE_IO_POSE_MODEL_POSE_MODEL_TEXT_READER_H_
#define CORE_IO_POSE_MODEL_POSE_MODEL_TEXT_READER_H_

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/io/pose_model/parsed_pose_model.h"
#include "core/io/pose_model/pose_model_camera_table.h"
#include "core/io/pose_model/pose_model_text_token_parser.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class PoseModelTextReader {
 public:
  static std::optional<ParsedPoseModel> Run(const std::filesystem::path& directory);

 private:
  static std::optional<PoseModelCameraTable> ReadCameras(const std::filesystem::path& path);
  static bool AddCamera(const std::vector<std::string_view>& tokens,
                        PoseModelTextTokenParser* parser, PoseModelCameraTable* table);
  static std::optional<domain::frame::SparseCamera> ParseCamera(
      const std::vector<std::string_view>& tokens, PoseModelTextTokenParser* parser);

  static std::optional<std::vector<domain::frame::SparseImage>> ReadImages(
      const std::filesystem::path& path);
  static std::optional<domain::frame::SparseImage> ParseImage(std::string_view line,
                                                              PoseModelTextTokenParser* parser);
  static bool HasValidObservations(std::string_view line, PoseModelTextTokenParser* parser);

  static std::optional<std::vector<ParsedPoseModel::Point>> ReadPoints(
      const std::filesystem::path& path);
  static std::optional<ParsedPoseModel::Point> ParsePoint(
      const std::vector<std::string_view>& tokens, PoseModelTextTokenParser* parser);
  static bool HasPointColumns(const std::vector<std::string_view>& tokens);
  static std::vector<std::uint32_t> ParseTrackImageIds(const std::vector<std::string_view>& tokens);
  static std::optional<std::array<std::uint8_t, 3>> ParseColor(
      const std::vector<std::string_view>& tokens);

  static std::optional<std::vector<std::string>> ReadLines(const std::filesystem::path& path);
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_POSE_MODEL_TEXT_READER_H_
