#include "core/io/pose_model/pose_model_binary_reader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>

#include "core/io/pose_model/pose_model_format_constants.h"
#include "core/io/pose_model/sparse_camera_model_catalog.h"
#include "core/io/pose_model/sparse_camera_model_name_converter.h"

namespace phase::core::io {

std::optional<ParsedPoseModel> PoseModelBinaryReader::Run(const std::filesystem::path& directory) {
  std::optional<PoseModelCameraTable> camera_table =
      ReadCameras(directory / PoseModelFormatConstants::kCamerasBinaryFile_);
  if (!camera_table) {
    return std::nullopt;
  }
  std::optional<std::vector<domain::frame::SparseImage>> images =
      ReadRecords<domain::frame::SparseImage>(
          directory / PoseModelFormatConstants::kImagesBinaryFile_,
          PoseModelFormatConstants::kMinImageRecordBytes_, &ReadImage);
  if (!images) {
    return std::nullopt;
  }
  std::optional<std::vector<ParsedPoseModel::Point>> points = ReadRecords<ParsedPoseModel::Point>(
      directory / PoseModelFormatConstants::kPointsBinaryFile_,
      PoseModelFormatConstants::kMinPointRecordBytes_, &ReadPoint);
  if (!points) {
    return std::nullopt;
  }
  ParsedPoseModel parsed;
  parsed.camera_table() = std::move(*camera_table);
  parsed.images() = std::move(*images);
  parsed.points() = std::move(*points);
  return parsed;
}

template <typename Record>
std::optional<std::vector<Record>> PoseModelBinaryReader::ReadRecords(
    const std::filesystem::path& path, std::uint64_t min_record_bytes,
    std::optional<Record> (*read_record)(PoseModelBinaryStream*)) {
  std::optional<PoseModelBinaryStream> stream = PoseModelBinaryStream::Open(path);
  if (!stream) {
    return std::nullopt;
  }
  const std::optional<std::uint64_t> count = stream->ReadCount(min_record_bytes);
  if (!count) {
    return std::nullopt;
  }
  std::vector<Record> records;
  records.reserve(static_cast<std::size_t>(*count));
  for (std::uint64_t index = 0; index < *count; ++index) {
    std::optional<Record> record = read_record(&*stream);
    if (!record) {
      return std::nullopt;
    }
    records.push_back(std::move(*record));
  }
  if (!stream->IsExhausted()) {
    return std::nullopt;
  }
  return records;
}

std::optional<PoseModelCameraTable> PoseModelBinaryReader::ReadCameras(
    const std::filesystem::path& path) {
  const std::optional<std::vector<CameraRecord>> records =
      ReadRecords<CameraRecord>(path, PoseModelFormatConstants::kCameraRecordBytes_, &ReadCamera);
  if (!records) {
    return std::nullopt;
  }
  PoseModelCameraTable table;
  for (const auto& record : *records) {
    if (!AddCamera(record, &table)) {
      return std::nullopt;
    }
  }
  return table;
}

std::optional<PoseModelBinaryReader::CameraRecord> PoseModelBinaryReader::ReadCamera(
    PoseModelBinaryStream* stream) {
  const std::optional<std::uint32_t> camera_id = stream->ReadUnsigned<std::uint32_t>();
  const std::optional<std::int32_t> model_id = stream->ReadInt32();
  const std::optional<std::uint64_t> width = stream->ReadUnsigned<std::uint64_t>();
  const std::optional<std::uint64_t> height = stream->ReadUnsigned<std::uint64_t>();
  if (!camera_id || !model_id || !width || !height) {
    return std::nullopt;
  }
  const std::optional<std::size_t> parameter_count =
      SparseCameraModelCatalog::ParameterCount(*model_id);
  if (!parameter_count) {
    return std::nullopt;
  }
  std::optional<std::vector<double>> parameters = ReadParameters(stream, *parameter_count);
  if (!parameters) {
    return std::nullopt;
  }
  CameraRecord record;
  record.model_id = *model_id;
  record.camera.set_camera_id(*camera_id);
  record.camera.set_width(*width);
  record.camera.set_height(*height);
  record.camera.params() = std::move(*parameters);
  return record;
}

std::optional<std::vector<double>> PoseModelBinaryReader::ReadParameters(
    PoseModelBinaryStream* stream, std::size_t count) {
  std::vector<double> parameters;
  parameters.reserve(count);
  for (std::size_t index = 0; index < count; ++index) {
    const std::optional<double> parameter = stream->ReadDouble();
    if (!parameter) {
      return std::nullopt;
    }
    parameters.push_back(*parameter);
  }
  return parameters;
}

bool PoseModelBinaryReader::AddCamera(const CameraRecord& record, PoseModelCameraTable* table) {
  if (!SparseCameraModelCatalog::IsSupported(record.model_id)) {
    return table->AddSkipped(record.camera, SparseCameraModelNameConverter::Run(record.model_id));
  }
  domain::frame::SparseCamera camera = record.camera;
  camera.set_model(static_cast<domain::frame::SparseCameraModel>(record.model_id));
  return table->AddSupported(camera);
}

std::optional<domain::frame::SparseImage> PoseModelBinaryReader::ReadImage(
    PoseModelBinaryStream* stream) {
  std::optional<domain::frame::SparseImage> image = ReadImageHeader(stream);
  if (!image) {
    return std::nullopt;
  }
  std::optional<std::string> name = stream->ReadNullTerminatedText();
  if (!name || name->empty()) {
    return std::nullopt;
  }
  image->set_name(*name);
  if (!SkipObservations(stream)) {
    return std::nullopt;
  }
  return image;
}

std::optional<domain::frame::SparseImage> PoseModelBinaryReader::ReadImageHeader(
    PoseModelBinaryStream* stream) {
  const std::optional<std::uint32_t> image_id = stream->ReadUnsigned<std::uint32_t>();
  const std::optional<std::array<double, PoseModelFormatConstants::kPoseValueCount_>> pose =
      stream->ReadDoubles<PoseModelFormatConstants::kPoseValueCount_>();
  const std::optional<std::uint32_t> camera_id = stream->ReadUnsigned<std::uint32_t>();
  if (!image_id || !pose || !camera_id ||
      !std::all_of(pose->begin(), pose->end(), [](double value) { return std::isfinite(value); })) {
    return std::nullopt;
  }
  const std::array<double, PoseModelFormatConstants::kPoseValueCount_>& values = *pose;
  domain::frame::SparseImage image;
  image.set_image_id(*image_id);
  image.set_camera_id(*camera_id);
  image.set_quaternion_camera_from_world(
      Eigen::Vector4d(values[0], values[1], values[2], values[3]));
  image.set_translation_camera_from_world(
      Eigen::Vector3d(values[PoseModelFormatConstants::kPoseTranslationValue_],
                      values[PoseModelFormatConstants::kPoseTranslationValue_ + 1],
                      values[PoseModelFormatConstants::kPoseTranslationValue_ + 2]));
  return image;
}

bool PoseModelBinaryReader::SkipObservations(PoseModelBinaryStream* stream) {
  const std::optional<std::uint64_t> observation_count =
      stream->ReadCount(PoseModelFormatConstants::kPoint2dBytes_);
  return observation_count &&
         stream->Skip(*observation_count * PoseModelFormatConstants::kPoint2dBytes_);
}

std::optional<ParsedPoseModel::Point> PoseModelBinaryReader::ReadPoint(
    PoseModelBinaryStream* stream) {
  const std::optional<std::uint64_t> point_id = stream->ReadUnsigned<std::uint64_t>();
  const std::optional<std::array<double, 3>> position = stream->ReadDoubles<3>();
  const std::optional<std::array<std::uint8_t, 3>> color = stream->ReadBytes<3>();
  const std::optional<double> error = stream->ReadDouble();
  const std::optional<std::uint64_t> track_length =
      stream->ReadCount(PoseModelFormatConstants::kTrackElementBytes_);
  if (!point_id || !position || !color || !error || !track_length) {
    return std::nullopt;
  }
  std::optional<std::vector<std::uint32_t>> track_image_ids =
      ReadTrackImageIds(stream, *track_length);
  if (!track_image_ids) {
    return std::nullopt;
  }
  ParsedPoseModel::Point point;
  point.set_point_id(*point_id);
  point.set_position(*position);
  point.set_color(*color);
  point.set_error(*error);
  point.set_track_length(*track_length);
  point.track_image_ids() = std::move(*track_image_ids);
  return point;
}

std::optional<std::vector<std::uint32_t>> PoseModelBinaryReader::ReadTrackImageIds(
    PoseModelBinaryStream* stream, std::uint64_t track_length) {
  std::vector<std::uint32_t> image_ids;
  image_ids.reserve(static_cast<std::size_t>(track_length));
  for (std::uint64_t element = 0; element < track_length; ++element) {
    const std::optional<std::uint32_t> image_id = stream->ReadUnsigned<std::uint32_t>();
    const std::optional<std::uint32_t> point2d_index = stream->ReadUnsigned<std::uint32_t>();
    if (!image_id || !point2d_index) {
      return std::nullopt;
    }
    image_ids.push_back(*image_id);
  }
  return image_ids;
}

}  // namespace phase::core::io
