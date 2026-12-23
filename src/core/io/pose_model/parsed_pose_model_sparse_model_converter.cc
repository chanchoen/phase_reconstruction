#include "core/io/pose_model/parsed_pose_model_sparse_model_converter.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <set>
#include <utility>

namespace phase::core::io {

std::shared_ptr<domain::frame::SparseModel> ParsedPoseModelSparseModelConverter::Run(
    ParsedPoseModel* parsed) {
  std::shared_ptr<domain::frame::SparseModel> model =
      std::make_shared<domain::frame::SparseModel>();
  if (!MoveImages(parsed, model.get()) || !HasRepresentableTrackLengths(parsed->points())) {
    return nullptr;
  }
  std::optional<std::vector<std::uint32_t>> track_image_ids =
      CalculateTrackImageIds(parsed->points());
  if (!track_image_ids) {
    return nullptr;
  }
  parsed->camera_table().MoveInto(model.get());
  CopyPoints(parsed->points(), model.get());
  model->point_track_image_ids() = std::move(*track_image_ids);
  if (!HasFinitePoints(*model)) {
    return nullptr;
  }
  return model;
}

bool ParsedPoseModelSparseModelConverter::MoveImages(ParsedPoseModel* parsed,
                                                     domain::frame::SparseModel* model) {
  const PoseModelCameraTable& table = parsed->camera_table();
  std::vector<std::uint32_t>& skipped_image_ids = model->skipped_image_ids();
  std::vector<domain::frame::SparseImage>& skipped_images = model->skipped_images();
  std::vector<domain::frame::SparseImage>& images = model->images();
  std::set<std::uint32_t> image_ids;
  for (auto& image : parsed->images()) {
    if (!image_ids.insert(image.image_id()).second) {
      return false;
    }
    if (table.HasSkippedCamera(image.camera_id())) {
      skipped_image_ids.push_back(image.image_id());
      skipped_images.push_back(std::move(image));
      continue;
    }
    if (!table.HasSupportedCamera(image.camera_id())) {
      return false;
    }
    images.push_back(std::move(image));
  }
  return true;
}

bool ParsedPoseModelSparseModelConverter::HasRepresentableTrackLengths(
    const std::vector<ParsedPoseModel::Point>& points) {
  for (const auto& point : points) {
    if (point.track_length() > static_cast<std::uint64_t>(std::numeric_limits<int>::max())) {
      return false;
    }
  }
  return true;
}

std::optional<std::vector<std::uint32_t>>
ParsedPoseModelSparseModelConverter::CalculateTrackImageIds(
    const std::vector<ParsedPoseModel::Point>& points) {
  std::vector<std::uint32_t> image_ids;
  for (const ParsedPoseModel::Point& point : points) {
    if (point.track_image_ids().size() != point.track_length()) {
      return std::nullopt;
    }
    image_ids.insert(image_ids.end(), point.track_image_ids().begin(),
                     point.track_image_ids().end());
  }
  return image_ids;
}

void ParsedPoseModelSparseModelConverter::CopyPoints(
    const std::vector<ParsedPoseModel::Point>& points, domain::frame::SparseModel* model) {
  const Eigen::Index count = static_cast<Eigen::Index>(points.size());
  std::vector<std::uint64_t>& point_ids = model->point_ids();
  Eigen::MatrixXf& point_positions = model->point_positions();
  Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& point_colors = model->point_colors();
  Eigen::VectorXf& point_errors = model->point_errors();
  Eigen::VectorXi& point_track_lengths = model->point_track_lengths();
  point_ids.reserve(points.size());
  point_positions.resize(count, 3);
  point_colors.resize(count, 3);
  point_errors.resize(count);
  point_track_lengths.resize(count);
  for (Eigen::Index row = 0; row < count; ++row) {
    const ParsedPoseModel::Point& point = points[static_cast<std::size_t>(row)];
    point_ids.push_back(point.point_id());
    const std::array<double, 3>& position = point.position();
    const std::array<std::uint8_t, 3>& color = point.color();
    for (int axis = 0; axis < 3; ++axis) {
      point_positions(row, axis) = static_cast<float>(position[axis]);
      point_colors(row, axis) = color[axis];
    }
    point_errors(row) = static_cast<float>(point.error());
    point_track_lengths(row) = static_cast<int>(point.track_length());
  }
}

bool ParsedPoseModelSparseModelConverter::HasFinitePoints(const domain::frame::SparseModel& model) {
  return model.point_positions().allFinite() && model.point_errors().allFinite();
}

}  // namespace phase::core::io
