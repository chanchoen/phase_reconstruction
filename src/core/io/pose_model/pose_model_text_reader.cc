#include "core/io/pose_model/pose_model_text_reader.h"

#include <cstddef>
#include <fstream>
#include <system_error>
#include <utility>

#include "core/io/pose_model/pose_model_format_constants.h"
#include "core/io/pose_model/sparse_camera_model_catalog.h"

namespace phase::core::io {

std::optional<ParsedPoseModel> PoseModelTextReader::Run(const std::filesystem::path& directory) {
  std::optional<PoseModelCameraTable> camera_table =
      ReadCameras(directory / PoseModelFormatConstants::kCamerasTextFile_);
  if (!camera_table) {
    return std::nullopt;
  }
  std::optional<std::vector<domain::frame::SparseImage>> images =
      ReadImages(directory / PoseModelFormatConstants::kImagesTextFile_);
  if (!images) {
    return std::nullopt;
  }
  std::optional<std::vector<ParsedPoseModel::Point>> points =
      ReadPoints(directory / PoseModelFormatConstants::kPointsTextFile_);
  if (!points) {
    return std::nullopt;
  }
  ParsedPoseModel parsed;
  parsed.camera_table() = std::move(*camera_table);
  parsed.images() = std::move(*images);
  parsed.points() = std::move(*points);
  return parsed;
}

std::optional<PoseModelCameraTable> PoseModelTextReader::ReadCameras(
    const std::filesystem::path& path) {
  const std::optional<std::vector<std::string>> lines = ReadLines(path);
  if (!lines) {
    return std::nullopt;
  }
  PoseModelTextTokenParser parser;
  PoseModelCameraTable table;
  for (const auto& raw_line : *lines) {
    const std::string_view line = PoseModelTextTokenParser::Trim(raw_line);
    if (!PoseModelTextTokenParser::IsDataLine(line)) {
      continue;
    }
    if (!AddCamera(PoseModelTextTokenParser::Tokenize(line), &parser, &table)) {
      return std::nullopt;
    }
  }
  return table;
}

bool PoseModelTextReader::AddCamera(const std::vector<std::string_view>& tokens,
                                    PoseModelTextTokenParser* parser, PoseModelCameraTable* table) {
  std::optional<domain::frame::SparseCamera> camera = ParseCamera(tokens, parser);
  if (!camera) {
    return false;
  }
  const std::string_view model_name = tokens[PoseModelFormatConstants::kCameraModelColumn_];
  const std::optional<int> model_id = SparseCameraModelCatalog::SupportedIdForName(model_name);
  if (!model_id) {
    return table->AddSkipped(*camera, model_name);
  }
  if (camera->params().size() != SparseCameraModelCatalog::ParameterCount(*model_id)) {
    return false;
  }
  camera->set_model(static_cast<domain::frame::SparseCameraModel>(*model_id));
  return table->AddSupported(*camera);
}

std::optional<domain::frame::SparseCamera> PoseModelTextReader::ParseCamera(
    const std::vector<std::string_view>& tokens, PoseModelTextTokenParser* parser) {
  if (tokens.size() < PoseModelFormatConstants::kCameraParameterColumn_) {
    return std::nullopt;
  }
  const std::optional<std::uint32_t> camera_id =
      PoseModelTextTokenParser::ParseUnsigned<std::uint32_t>(
          tokens[PoseModelFormatConstants::kCameraIdColumn_]);
  const std::optional<std::uint64_t> width = PoseModelTextTokenParser::ParseUnsigned<std::uint64_t>(
      tokens[PoseModelFormatConstants::kCameraWidthColumn_]);
  const std::optional<std::uint64_t> height =
      PoseModelTextTokenParser::ParseUnsigned<std::uint64_t>(
          tokens[PoseModelFormatConstants::kCameraHeightColumn_]);
  if (!camera_id || !width || !height) {
    return std::nullopt;
  }
  std::optional<std::vector<double>> parameters = parser->ParseDoubles(
      tokens, PoseModelFormatConstants::kCameraParameterColumn_, tokens.size());
  if (!parameters) {
    return std::nullopt;
  }
  domain::frame::SparseCamera camera;
  camera.set_camera_id(*camera_id);
  camera.set_width(*width);
  camera.set_height(*height);
  camera.params() = std::move(*parameters);
  return camera;
}

std::optional<std::vector<domain::frame::SparseImage>> PoseModelTextReader::ReadImages(
    const std::filesystem::path& path) {
  const std::optional<std::vector<std::string>> lines = ReadLines(path);
  if (!lines) {
    return std::nullopt;
  }
  PoseModelTextTokenParser parser;
  std::vector<domain::frame::SparseImage> images;
  for (std::size_t line_index = 0; line_index < lines->size(); ++line_index) {
    const std::string_view line = PoseModelTextTokenParser::Trim((*lines)[line_index]);
    if (!PoseModelTextTokenParser::IsDataLine(line)) {
      continue;
    }
    std::optional<domain::frame::SparseImage> image = ParseImage(line, &parser);
    if (!image) {
      return std::nullopt;
    }
    ++line_index;
    if (line_index >= lines->size() || !HasValidObservations((*lines)[line_index], &parser)) {
      return std::nullopt;
    }
    images.push_back(std::move(*image));
  }
  return images;
}

std::optional<domain::frame::SparseImage> PoseModelTextReader::ParseImage(
    std::string_view line, PoseModelTextTokenParser* parser) {
  const std::vector<std::string_view> tokens = PoseModelTextTokenParser::Tokenize(line);
  if (tokens.size() <= PoseModelFormatConstants::kImageNameColumn_) {
    return std::nullopt;
  }
  const std::optional<std::uint32_t> image_id =
      PoseModelTextTokenParser::ParseUnsigned<std::uint32_t>(
          tokens[PoseModelFormatConstants::kImageIdColumn_]);
  const std::optional<std::uint32_t> camera_id =
      PoseModelTextTokenParser::ParseUnsigned<std::uint32_t>(
          tokens[PoseModelFormatConstants::kImageCameraIdColumn_]);
  if (!image_id || !camera_id) {
    return std::nullopt;
  }
  const std::optional<std::vector<double>> pose = parser->ParseDoubles(
      tokens, PoseModelFormatConstants::kImagePoseColumn_,
      PoseModelFormatConstants::kImagePoseColumn_ + PoseModelFormatConstants::kPoseValueCount_);
  if (!pose) {
    return std::nullopt;
  }
  const std::vector<double>& values = *pose;
  domain::frame::SparseImage image;
  image.set_image_id(*image_id);
  image.set_camera_id(*camera_id);
  image.set_quaternion_camera_from_world(
      Eigen::Vector4d(values[0], values[1], values[2], values[3]));
  image.set_translation_camera_from_world(
      Eigen::Vector3d(values[PoseModelFormatConstants::kPoseTranslationValue_],
                      values[PoseModelFormatConstants::kPoseTranslationValue_ + 1],
                      values[PoseModelFormatConstants::kPoseTranslationValue_ + 2]));
  const std::size_t name_begin = static_cast<std::size_t>(
      tokens[PoseModelFormatConstants::kImageNameColumn_].data() - line.data());
  image.set_name(std::string(line.substr(name_begin)));
  return image;
}

bool PoseModelTextReader::HasValidObservations(std::string_view line,
                                               PoseModelTextTokenParser* parser) {
  const std::vector<std::string_view> tokens =
      PoseModelTextTokenParser::Tokenize(PoseModelTextTokenParser::Trim(line));
  return tokens.size() % PoseModelFormatConstants::kObservationValueCount_ == 0 &&
         parser->ParseDoubles(tokens, 0, tokens.size()).has_value();
}

std::optional<std::vector<ParsedPoseModel::Point>> PoseModelTextReader::ReadPoints(
    const std::filesystem::path& path) {
  const std::optional<std::vector<std::string>> lines = ReadLines(path);
  if (!lines) {
    return std::nullopt;
  }
  PoseModelTextTokenParser parser;
  std::vector<ParsedPoseModel::Point> points;
  for (const auto& raw_line : *lines) {
    const std::string_view line = PoseModelTextTokenParser::Trim(raw_line);
    if (!PoseModelTextTokenParser::IsDataLine(line)) {
      continue;
    }
    const std::optional<ParsedPoseModel::Point> point =
        ParsePoint(PoseModelTextTokenParser::Tokenize(line), &parser);
    if (!point) {
      return std::nullopt;
    }
    points.push_back(*point);
  }
  return points;
}

std::optional<ParsedPoseModel::Point> PoseModelTextReader::ParsePoint(
    const std::vector<std::string_view>& tokens, PoseModelTextTokenParser* parser) {
  if (!HasPointColumns(tokens)) {
    return std::nullopt;
  }
  const std::optional<std::uint64_t> point_id =
      PoseModelTextTokenParser::ParseUnsigned<std::uint64_t>(
          tokens[PoseModelFormatConstants::kPointIdColumn_]);
  const std::optional<double> error =
      parser->ParseDouble(tokens[PoseModelFormatConstants::kPointErrorColumn_]);
  const std::optional<std::vector<double>> position =
      parser->ParseDoubles(tokens, PoseModelFormatConstants::kPointPositionColumn_,
                           PoseModelFormatConstants::kPointColorColumn_);
  const std::optional<std::array<std::uint8_t, 3>> color = ParseColor(tokens);
  if (!point_id || !error || !position || !color ||
      !PoseModelTextTokenParser::AreUnsigned<std::uint32_t>(
          tokens, PoseModelFormatConstants::kPointTrackColumn_)) {
    return std::nullopt;
  }
  ParsedPoseModel::Point point;
  point.set_point_id(*point_id);
  point.set_error(*error);
  point.position() = {(*position)[0], (*position)[1], (*position)[2]};
  point.set_color(*color);
  point.set_track_length((tokens.size() - PoseModelFormatConstants::kPointTrackColumn_) /
                         PoseModelFormatConstants::kTrackElementValueCount_);
  point.track_image_ids() = ParseTrackImageIds(tokens);
  return point;
}

std::vector<std::uint32_t> PoseModelTextReader::ParseTrackImageIds(
    const std::vector<std::string_view>& tokens) {
  std::vector<std::uint32_t> image_ids;
  for (std::size_t column = PoseModelFormatConstants::kPointTrackColumn_; column < tokens.size();
       column += PoseModelFormatConstants::kTrackElementValueCount_) {
    image_ids.push_back(*PoseModelTextTokenParser::ParseUnsigned<std::uint32_t>(tokens[column]));
  }
  return image_ids;
}

bool PoseModelTextReader::HasPointColumns(const std::vector<std::string_view>& tokens) {
  return tokens.size() >= PoseModelFormatConstants::kPointTrackColumn_ &&
         (tokens.size() - PoseModelFormatConstants::kPointTrackColumn_) %
                 PoseModelFormatConstants::kTrackElementValueCount_ ==
             0;
}

std::optional<std::array<std::uint8_t, 3>> PoseModelTextReader::ParseColor(
    const std::vector<std::string_view>& tokens) {
  std::array<std::uint8_t, 3> color = {0, 0, 0};
  for (std::size_t channel = 0; channel < color.size(); ++channel) {
    const std::optional<std::uint8_t> value = PoseModelTextTokenParser::ParseUnsigned<std::uint8_t>(
        tokens[PoseModelFormatConstants::kPointColorColumn_ + channel]);
    if (!value) {
      return std::nullopt;
    }
    color[channel] = *value;
  }
  return color;
}

std::optional<std::vector<std::string>> PoseModelTextReader::ReadLines(
    const std::filesystem::path& path) {
  std::error_code error;
  const std::uintmax_t file_size = std::filesystem::file_size(path, error);
  if (error || file_size > PoseModelFormatConstants::kMaxTextFileBytes_) {
    return std::nullopt;
  }
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    return std::nullopt;
  }
  std::vector<std::string> lines;
  std::string line;
  while (std::getline(file, line)) {
    lines.push_back(line);
  }
  if (file.bad()) {
    return std::nullopt;
  }
  return lines;
}

}  // namespace phase::core::io
