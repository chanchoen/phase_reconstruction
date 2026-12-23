#include "domain/sfm/sfm_reconstruction.h"

namespace phase::domain::sfm {

bool SfmReconstruction::IsValid() const {
  const std::size_t image_count = image_names_.size();
  if (image_ids_.size() != image_count || image_camera_indices_.size() != image_count ||
      is_registered_.size() != image_count || rotations_camera_from_world_.size() != image_count ||
      static_cast<std::size_t>(translations_camera_from_world_.rows()) != image_count) {
    return false;
  }
  for (const std::uint32_t camera_index : image_camera_indices_) {
    if (camera_index >= cameras_.size()) {
      return false;
    }
  }
  if (!tracks_.IsValid() ||
      static_cast<std::size_t>(point_positions_.rows()) != tracks_.TrackCount()) {
    return false;
  }
  for (const std::uint32_t image_index : tracks_.image_indices()) {
    if (image_index >= image_count) {
      return false;
    }
  }
  return true;
}

std::size_t SfmReconstruction::ImageCount() const {
  return image_names_.size();
}

std::size_t SfmReconstruction::RegisteredImageCount() const {
  std::size_t count = 0;
  for (const std::uint8_t is_registered : is_registered_) {
    count += is_registered != 0 ? 1 : 0;
  }
  return count;
}

std::size_t SfmReconstruction::PointCount() const {
  return static_cast<std::size_t>(point_positions_.rows());
}

const std::vector<frame::SparseCamera>& SfmReconstruction::cameras() const {
  return cameras_;
}

std::vector<frame::SparseCamera>& SfmReconstruction::cameras() {
  return cameras_;
}

void SfmReconstruction::set_cameras(const std::vector<frame::SparseCamera>& cameras) {
  cameras_ = cameras;
}

const std::vector<std::uint32_t>& SfmReconstruction::image_ids() const {
  return image_ids_;
}

std::vector<std::uint32_t>& SfmReconstruction::image_ids() {
  return image_ids_;
}

void SfmReconstruction::set_image_ids(const std::vector<std::uint32_t>& image_ids) {
  image_ids_ = image_ids;
}

const std::vector<std::string>& SfmReconstruction::image_names() const {
  return image_names_;
}

std::vector<std::string>& SfmReconstruction::image_names() {
  return image_names_;
}

void SfmReconstruction::set_image_names(const std::vector<std::string>& image_names) {
  image_names_ = image_names;
}

const std::vector<std::uint32_t>& SfmReconstruction::image_camera_indices() const {
  return image_camera_indices_;
}

std::vector<std::uint32_t>& SfmReconstruction::image_camera_indices() {
  return image_camera_indices_;
}

void SfmReconstruction::set_image_camera_indices(
    const std::vector<std::uint32_t>& image_camera_indices) {
  image_camera_indices_ = image_camera_indices;
}

const std::vector<std::uint8_t>& SfmReconstruction::is_registered() const {
  return is_registered_;
}

std::vector<std::uint8_t>& SfmReconstruction::is_registered() {
  return is_registered_;
}

void SfmReconstruction::set_is_registered(const std::vector<std::uint8_t>& is_registered) {
  is_registered_ = is_registered;
}

const std::vector<Eigen::Matrix3d>& SfmReconstruction::rotations_camera_from_world() const {
  return rotations_camera_from_world_;
}

std::vector<Eigen::Matrix3d>& SfmReconstruction::rotations_camera_from_world() {
  return rotations_camera_from_world_;
}

void SfmReconstruction::set_rotations_camera_from_world(
    const std::vector<Eigen::Matrix3d>& rotations_camera_from_world) {
  rotations_camera_from_world_ = rotations_camera_from_world;
}

const Eigen::Matrix<double, Eigen::Dynamic, 3>& SfmReconstruction::translations_camera_from_world()
    const {
  return translations_camera_from_world_;
}

Eigen::Matrix<double, Eigen::Dynamic, 3>& SfmReconstruction::translations_camera_from_world() {
  return translations_camera_from_world_;
}

void SfmReconstruction::set_translations_camera_from_world(
    const Eigen::Matrix<double, Eigen::Dynamic, 3>& translations_camera_from_world) {
  translations_camera_from_world_ = translations_camera_from_world;
}

const Eigen::Matrix<double, Eigen::Dynamic, 3>& SfmReconstruction::point_positions() const {
  return point_positions_;
}

Eigen::Matrix<double, Eigen::Dynamic, 3>& SfmReconstruction::point_positions() {
  return point_positions_;
}

void SfmReconstruction::set_point_positions(
    const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_positions) {
  point_positions_ = point_positions;
}

const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& SfmReconstruction::point_colors() const {
  return point_colors_;
}

Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& SfmReconstruction::point_colors() {
  return point_colors_;
}

void SfmReconstruction::set_point_colors(
    const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& point_colors) {
  point_colors_ = point_colors;
}

const Eigen::VectorXd& SfmReconstruction::point_errors() const {
  return point_errors_;
}

Eigen::VectorXd& SfmReconstruction::point_errors() {
  return point_errors_;
}

void SfmReconstruction::set_point_errors(const Eigen::VectorXd& point_errors) {
  point_errors_ = point_errors;
}

const TrackSet& SfmReconstruction::tracks() const {
  return tracks_;
}

TrackSet& SfmReconstruction::tracks() {
  return tracks_;
}

void SfmReconstruction::set_tracks(const TrackSet& tracks) {
  tracks_ = tracks;
}

}  // namespace phase::domain::sfm
