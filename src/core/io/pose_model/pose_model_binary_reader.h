#ifndef CORE_IO_POSE_MODEL_POSE_MODEL_BINARY_READER_H_
#define CORE_IO_POSE_MODEL_POSE_MODEL_BINARY_READER_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

#include "core/io/pose_model/parsed_pose_model.h"
#include "core/io/pose_model/pose_model_binary_stream.h"
#include "core/io/pose_model/pose_model_camera_table.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class PoseModelBinaryReader {
 public:
  static std::optional<ParsedPoseModel> Run(const std::filesystem::path& directory);

 private:
  struct CameraRecord {
    domain::frame::SparseCamera camera;
    std::int32_t model_id = 0;
  };

  template <typename Record>
  static std::optional<std::vector<Record>> ReadRecords(
      const std::filesystem::path& path, std::uint64_t min_record_bytes,
      std::optional<Record> (*read_record)(PoseModelBinaryStream*));

  static std::optional<PoseModelCameraTable> ReadCameras(const std::filesystem::path& path);
  static std::optional<CameraRecord> ReadCamera(PoseModelBinaryStream* stream);
  static std::optional<std::vector<double>> ReadParameters(PoseModelBinaryStream* stream,
                                                           std::size_t count);
  static bool AddCamera(const CameraRecord& record, PoseModelCameraTable* table);

  static std::optional<domain::frame::SparseImage> ReadImage(PoseModelBinaryStream* stream);
  static std::optional<domain::frame::SparseImage> ReadImageHeader(PoseModelBinaryStream* stream);
  static bool SkipObservations(PoseModelBinaryStream* stream);

  static std::optional<ParsedPoseModel::Point> ReadPoint(PoseModelBinaryStream* stream);
  static std::optional<std::vector<std::uint32_t>> ReadTrackImageIds(PoseModelBinaryStream* stream,
                                                                     std::uint64_t track_length);
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_POSE_MODEL_BINARY_READER_H_
