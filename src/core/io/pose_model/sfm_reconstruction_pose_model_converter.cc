#include "core/io/pose_model/sfm_reconstruction_pose_model_converter.h"

#include <string>
#include <utility>

#include "core/geometry/transform/rotation_converter.h"
#include "core/io/pose_model/sparse_camera_model_catalog.h"
#include "core/io/pose_model/sparse_camera_model_name_converter.h"

namespace phase::core::io {

std::optional<ParsedPoseModel> SfmReconstructionPoseModelConverter::Run(
    const domain::sfm::SfmReconstruction& reconstruction) {
  if (!reconstruction.IsValid()) {
    return std::nullopt;
  }
  std::optional<PoseModelCameraTable> cameras = ConvertCameras(reconstruction);
  std::optional<std::vector<domain::frame::SparseImage>> images = ConvertImages(reconstruction);
  if (!cameras.has_value() || !images.has_value()) {
    return std::nullopt;
  }
  ParsedPoseModel parsed;
  parsed.camera_table() = std::move(*cameras);
  parsed.images() = std::move(*images);
  parsed.points() = ConvertPoints(reconstruction);
  return parsed;
}

std::optional<PoseModelCameraTable> SfmReconstructionPoseModelConverter::ConvertCameras(
    const domain::sfm::SfmReconstruction& reconstruction) {
  PoseModelCameraTable table;
  for (const auto& camera : reconstruction.cameras()) {
    const int model_id = static_cast<int>(camera.model());
    const bool is_added =
        SparseCameraModelCatalog::IsSupported(model_id)
            ? table.AddSupported(camera)
            : table.AddSkipped(camera, SparseCameraModelNameConverter::Run(model_id));
    if (!is_added) {
      return std::nullopt;
    }
  }
  return table;
}

std::optional<std::vector<domain::frame::SparseImage>>
SfmReconstructionPoseModelConverter::ConvertImages(
    const domain::sfm::SfmReconstruction& reconstruction) {
  const Eigen::Matrix<double, Eigen::Dynamic, 3>& translations =
      reconstruction.translations_camera_from_world();
  std::vector<domain::frame::SparseImage> images;
  images.reserve(reconstruction.RegisteredImageCount());
  for (std::size_t image = 0; image < reconstruction.ImageCount(); ++image) {
    if (reconstruction.is_registered()[image] == 0) {
      continue;
    }
    const Eigen::Vector4d quaternion = geometry::RotationConverter::ToQuaternion(
        reconstruction.rotations_camera_from_world()[image]);
    const Eigen::Vector3d translation =
        translations.row(static_cast<Eigen::Index>(image)).transpose();
    const std::string& name = reconstruction.image_names()[image];
    if (name.empty() || !quaternion.allFinite() || !translation.allFinite()) {
      return std::nullopt;
    }
    domain::frame::SparseImage converted;
    converted.set_image_id(reconstruction.image_ids()[image]);
    converted.set_camera_id(
        reconstruction.cameras()[reconstruction.image_camera_indices()[image]].camera_id());
    converted.set_quaternion_camera_from_world(quaternion);
    converted.set_translation_camera_from_world(translation);
    converted.set_name(name);
    images.push_back(std::move(converted));
  }
  return images;
}

std::vector<ParsedPoseModel::Point> SfmReconstructionPoseModelConverter::ConvertPoints(
    const domain::sfm::SfmReconstruction& reconstruction) {
  const Eigen::Matrix<double, Eigen::Dynamic, 3>& positions = reconstruction.point_positions();
  const bool has_colors = reconstruction.point_colors().rows() == positions.rows();
  const bool has_errors = reconstruction.point_errors().size() == positions.rows();
  std::vector<ParsedPoseModel::Point> points;
  for (std::size_t track = 0; track < reconstruction.tracks().TrackCount(); ++track) {
    std::vector<std::uint32_t> image_ids = RegisteredImageIds(reconstruction, track);
    if (image_ids.size() < kMinTrackLength_) {
      continue;
    }
    const Eigen::Index row = static_cast<Eigen::Index>(track);
    ParsedPoseModel::Point point;
    point.set_point_id(track + 1);
    point.set_position({positions(row, 0), positions(row, 1), positions(row, 2)});
    for (Eigen::Index channel = 0; channel < positions.cols(); ++channel) {
      point.color()[static_cast<std::size_t>(channel)] =
          has_colors ? reconstruction.point_colors()(row, channel) : kUnknownColor_;
    }
    point.set_error(has_errors ? reconstruction.point_errors()(row) : kUnknownError_);
    point.set_track_length(image_ids.size());
    point.track_image_ids() = std::move(image_ids);
    points.push_back(std::move(point));
  }
  return points;
}

std::vector<std::uint32_t> SfmReconstructionPoseModelConverter::RegisteredImageIds(
    const domain::sfm::SfmReconstruction& reconstruction, std::size_t track) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  std::vector<std::uint32_t> image_ids;
  for (std::uint32_t observation = tracks.track_offsets()[track];
       observation < tracks.track_offsets()[track + 1]; ++observation) {
    const std::uint32_t image = tracks.image_indices()[observation];
    if (reconstruction.is_registered()[image] != 0) {
      image_ids.push_back(reconstruction.image_ids()[image]);
    }
  }
  return image_ids;
}

}  // namespace phase::core::io
