#include "core/io/pose_model/parsed_pose_model.h"

namespace phase::core::io {

std::uint64_t ParsedPoseModel::Point::point_id() const {
  return point_id_;
}

void ParsedPoseModel::Point::set_point_id(std::uint64_t point_id) {
  point_id_ = point_id;
}

const std::array<double, 3>& ParsedPoseModel::Point::position() const {
  return position_;
}

std::array<double, 3>& ParsedPoseModel::Point::position() {
  return position_;
}

void ParsedPoseModel::Point::set_position(const std::array<double, 3>& position) {
  position_ = position;
}

const std::array<std::uint8_t, 3>& ParsedPoseModel::Point::color() const {
  return color_;
}

std::array<std::uint8_t, 3>& ParsedPoseModel::Point::color() {
  return color_;
}

void ParsedPoseModel::Point::set_color(const std::array<std::uint8_t, 3>& color) {
  color_ = color;
}

double ParsedPoseModel::Point::error() const {
  return error_;
}

void ParsedPoseModel::Point::set_error(double error) {
  error_ = error;
}

std::uint64_t ParsedPoseModel::Point::track_length() const {
  return track_length_;
}

void ParsedPoseModel::Point::set_track_length(std::uint64_t track_length) {
  track_length_ = track_length;
}

const std::vector<std::uint32_t>& ParsedPoseModel::Point::track_image_ids() const {
  return track_image_ids_;
}

std::vector<std::uint32_t>& ParsedPoseModel::Point::track_image_ids() {
  return track_image_ids_;
}

void ParsedPoseModel::Point::set_track_image_ids(
    const std::vector<std::uint32_t>& track_image_ids) {
  track_image_ids_ = track_image_ids;
}

const PoseModelCameraTable& ParsedPoseModel::camera_table() const {
  return camera_table_;
}

PoseModelCameraTable& ParsedPoseModel::camera_table() {
  return camera_table_;
}

void ParsedPoseModel::set_camera_table(const PoseModelCameraTable& camera_table) {
  camera_table_ = camera_table;
}

const std::vector<domain::frame::SparseImage>& ParsedPoseModel::images() const {
  return images_;
}

std::vector<domain::frame::SparseImage>& ParsedPoseModel::images() {
  return images_;
}

void ParsedPoseModel::set_images(const std::vector<domain::frame::SparseImage>& images) {
  images_ = images;
}

const std::vector<ParsedPoseModel::Point>& ParsedPoseModel::points() const {
  return points_;
}

std::vector<ParsedPoseModel::Point>& ParsedPoseModel::points() {
  return points_;
}

void ParsedPoseModel::set_points(const std::vector<Point>& points) {
  points_ = points;
}

}  // namespace phase::core::io
