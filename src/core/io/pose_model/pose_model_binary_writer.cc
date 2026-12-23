#include "core/io/pose_model/pose_model_binary_writer.h"

#include <string>
#include <system_error>

#include "core/geometry/transform/rotation_converter.h"
#include "core/io/binary/byte_writer.h"
#include "core/io/path/atomic_file_writer.h"
#include "core/io/pose_model/pose_model_format_constants.h"
#include "core/io/pose_model/sfm_reconstruction_pose_model_converter.h"

namespace phase::core::io {

bool PoseModelBinaryWriter::Run(const domain::sfm::SfmReconstruction& reconstruction,
                                const std::filesystem::path& directory) {
  if (!reconstruction.IsValid()) {
    return false;
  }
  std::error_code error;
  std::filesystem::create_directories(directory, error);
  if (error) {
    return false;
  }
  const ModelLayout layout = CalculateLayout(reconstruction);
  return WriteFile(directory, PoseModelFormatConstants::kCamerasBinaryFile_,
                   EncodeCameras(reconstruction)) &&
         WriteFile(directory, PoseModelFormatConstants::kImagesBinaryFile_,
                   EncodeImages(reconstruction, layout)) &&
         WriteFile(directory, PoseModelFormatConstants::kPointsBinaryFile_,
                   EncodePoints(reconstruction, layout));
}

PoseModelBinaryWriter::ModelLayout PoseModelBinaryWriter::CalculateLayout(
    const domain::sfm::SfmReconstruction& reconstruction) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  const std::vector<std::uint32_t>& image_indices = tracks.image_indices();
  const std::vector<std::uint32_t>& track_offsets = tracks.track_offsets();
  const std::vector<std::uint8_t>& is_registered = reconstruction.is_registered();
  ModelLayout layout;
  layout.is_written_track.assign(tracks.TrackCount(), 0);
  layout.registered_track_lengths.assign(tracks.TrackCount(), 0);
  layout.observations_of_image.resize(reconstruction.ImageCount());
  layout.slot_of_observation.assign(tracks.ObservationCount(), 0);
  for (std::size_t track = 0; track < tracks.TrackCount(); ++track) {
    std::uint32_t registered_count = 0;
    for (std::uint32_t observation = track_offsets[track]; observation < track_offsets[track + 1];
         ++observation) {
      registered_count += is_registered[image_indices[observation]] != 0 ? 1 : 0;
    }
    layout.registered_track_lengths[track] = registered_count;
    if (registered_count < SfmReconstructionPoseModelConverter::kMinTrackLength_) {
      continue;
    }
    layout.is_written_track[track] = 1;
    ++layout.written_track_count;
    for (std::uint32_t observation = track_offsets[track]; observation < track_offsets[track + 1];
         ++observation) {
      const std::uint32_t image = image_indices[observation];
      if (is_registered[image] == 0) {
        continue;
      }
      layout.slot_of_observation[observation] =
          static_cast<std::uint32_t>(layout.observations_of_image[image].size());
      layout.observations_of_image[image].push_back(observation);
    }
  }
  layout.point_id_of_observation = CalculatePointIds(tracks);
  return layout;
}

std::vector<std::uint64_t> PoseModelBinaryWriter::CalculatePointIds(
    const domain::sfm::TrackSet& tracks) {
  std::vector<std::uint64_t> point_id_of_observation(tracks.ObservationCount(), 0);
  for (std::size_t track = 0; track < tracks.TrackCount(); ++track) {
    for (std::uint32_t observation = tracks.track_offsets()[track];
         observation < tracks.track_offsets()[track + 1]; ++observation) {
      point_id_of_observation[observation] = track + 1;
    }
  }
  return point_id_of_observation;
}

std::vector<std::uint8_t> PoseModelBinaryWriter::EncodeCameras(
    const domain::sfm::SfmReconstruction& reconstruction) {
  ByteWriter writer;
  writer.AppendUint64(reconstruction.cameras().size());
  for (const auto& camera : reconstruction.cameras()) {
    writer.AppendUint32(camera.camera_id());
    writer.AppendInt32(static_cast<std::int32_t>(camera.model()));
    writer.AppendUint64(camera.width());
    writer.AppendUint64(camera.height());
    for (const double parameter : camera.params()) {
      writer.AppendDouble(parameter);
    }
  }
  return writer.ReleaseBytes();
}

std::vector<std::uint8_t> PoseModelBinaryWriter::EncodeImages(
    const domain::sfm::SfmReconstruction& reconstruction, const ModelLayout& layout) {
  const Eigen::Matrix<float, Eigen::Dynamic, 2>& positions = reconstruction.tracks().positions();
  const Eigen::Matrix<double, Eigen::Dynamic, 3>& translations =
      reconstruction.translations_camera_from_world();
  ByteWriter writer;
  writer.AppendUint64(reconstruction.RegisteredImageCount());
  for (std::size_t image = 0; image < reconstruction.ImageCount(); ++image) {
    if (reconstruction.is_registered()[image] == 0) {
      continue;
    }
    const Eigen::Vector4d quaternion = geometry::RotationConverter::ToQuaternion(
        reconstruction.rotations_camera_from_world()[image]);
    writer.AppendUint32(reconstruction.image_ids()[image]);
    for (Eigen::Index component = 0; component < quaternion.size(); ++component) {
      writer.AppendDouble(quaternion(component));
    }
    for (Eigen::Index axis = 0; axis < translations.cols(); ++axis) {
      writer.AppendDouble(translations(static_cast<Eigen::Index>(image), axis));
    }
    writer.AppendUint32(
        reconstruction.cameras()[reconstruction.image_camera_indices()[image]].camera_id());
    const std::string& name = reconstruction.image_names()[image];
    writer.AppendBytes(reinterpret_cast<const std::uint8_t*>(name.data()), name.size());
    writer.AppendUint8(0);
    const std::vector<std::uint32_t>& observations = layout.observations_of_image[image];
    writer.AppendUint64(observations.size());
    for (const std::uint32_t observation : observations) {
      writer.AppendDouble(positions(observation, 0));
      writer.AppendDouble(positions(observation, 1));
      writer.AppendUint64(layout.point_id_of_observation[observation]);
    }
  }
  return writer.ReleaseBytes();
}

std::vector<std::uint8_t> PoseModelBinaryWriter::EncodePoints(
    const domain::sfm::SfmReconstruction& reconstruction, const ModelLayout& layout) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  const Eigen::Matrix<double, Eigen::Dynamic, 3>& points = reconstruction.point_positions();
  const bool has_colors = reconstruction.point_colors().rows() == points.rows();
  const bool has_errors = reconstruction.point_errors().size() == points.rows();
  ByteWriter writer;
  writer.AppendUint64(layout.written_track_count);
  for (std::size_t track = 0; track < tracks.TrackCount(); ++track) {
    if (layout.is_written_track[track] == 0) {
      continue;
    }
    writer.AppendUint64(track + 1);
    for (Eigen::Index axis = 0; axis < points.cols(); ++axis) {
      writer.AppendDouble(points(static_cast<Eigen::Index>(track), axis));
    }
    for (Eigen::Index channel = 0; channel < points.cols(); ++channel) {
      writer.AppendUint8(
          has_colors ? reconstruction.point_colors()(static_cast<Eigen::Index>(track), channel)
                     : SfmReconstructionPoseModelConverter::kUnknownColor_);
    }
    writer.AppendDouble(has_errors ? reconstruction.point_errors()(static_cast<Eigen::Index>(track))
                                   : SfmReconstructionPoseModelConverter::kUnknownError_);
    writer.AppendUint64(layout.registered_track_lengths[track]);
    for (std::uint32_t observation = tracks.track_offsets()[track];
         observation < tracks.track_offsets()[track + 1]; ++observation) {
      const std::uint32_t image = tracks.image_indices()[observation];
      if (reconstruction.is_registered()[image] == 0) {
        continue;
      }
      writer.AppendUint32(reconstruction.image_ids()[image]);
      writer.AppendUint32(layout.slot_of_observation[observation]);
    }
  }
  return writer.ReleaseBytes();
}

bool PoseModelBinaryWriter::WriteFile(const std::filesystem::path& directory, std::string_view name,
                                      const std::vector<std::uint8_t>& bytes) {
  return AtomicFileWriter::Run(
      directory / name,
      std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
}

}  // namespace phase::core::io
