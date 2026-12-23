#include "domain/sfm/view_graph.h"

#include <cmath>

namespace phase::domain::sfm {

std::uint32_t ViewGraphImage::image_id() const {
  return image_id_;
}

void ViewGraphImage::set_image_id(std::uint32_t image_id) {
  image_id_ = image_id;
}

const std::string& ViewGraphImage::name() const {
  return name_;
}

void ViewGraphImage::set_name(const std::string& name) {
  name_ = name;
}

std::size_t ViewGraphImage::camera_index() const {
  return camera_index_;
}

void ViewGraphImage::set_camera_index(std::size_t camera_index) {
  camera_index_ = camera_index;
}

const Eigen::Matrix<float, Eigen::Dynamic, 2>& ViewGraphImage::keypoints() const {
  return keypoints_;
}

Eigen::Matrix<float, Eigen::Dynamic, 2>& ViewGraphImage::keypoints() {
  return keypoints_;
}

void ViewGraphImage::set_keypoints(const Eigen::Matrix<float, Eigen::Dynamic, 2>& keypoints) {
  keypoints_ = keypoints;
}

std::size_t ViewGraphPair::MatchCount() const {
  return static_cast<std::size_t>(matches_.rows());
}

std::size_t ViewGraphPair::first_image() const {
  return first_image_;
}

void ViewGraphPair::set_first_image(std::size_t first_image) {
  first_image_ = first_image;
}

std::size_t ViewGraphPair::second_image() const {
  return second_image_;
}

void ViewGraphPair::set_second_image(std::size_t second_image) {
  second_image_ = second_image;
}

TwoViewConfiguration ViewGraphPair::configuration() const {
  return configuration_;
}

void ViewGraphPair::set_configuration(TwoViewConfiguration configuration) {
  configuration_ = configuration;
}

const Eigen::Matrix3d& ViewGraphPair::fundamental() const {
  return fundamental_;
}

Eigen::Matrix3d& ViewGraphPair::fundamental() {
  return fundamental_;
}

void ViewGraphPair::set_fundamental(const Eigen::Matrix3d& fundamental) {
  fundamental_ = fundamental;
}

const Eigen::Matrix3d& ViewGraphPair::essential() const {
  return essential_;
}

Eigen::Matrix3d& ViewGraphPair::essential() {
  return essential_;
}

void ViewGraphPair::set_essential(const Eigen::Matrix3d& essential) {
  essential_ = essential;
}

const Eigen::Matrix3d& ViewGraphPair::homography() const {
  return homography_;
}

Eigen::Matrix3d& ViewGraphPair::homography() {
  return homography_;
}

void ViewGraphPair::set_homography(const Eigen::Matrix3d& homography) {
  homography_ = homography;
}

const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& ViewGraphPair::matches() const {
  return matches_;
}

Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& ViewGraphPair::matches() {
  return matches_;
}

void ViewGraphPair::set_matches(const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& matches) {
  matches_ = matches;
}

const Eigen::Matrix3d& ViewGraphPair::rotation_second_from_first() const {
  return rotation_second_from_first_;
}

Eigen::Matrix3d& ViewGraphPair::rotation_second_from_first() {
  return rotation_second_from_first_;
}

void ViewGraphPair::set_rotation_second_from_first(
    const Eigen::Matrix3d& rotation_second_from_first) {
  rotation_second_from_first_ = rotation_second_from_first;
}

const Eigen::Vector3d& ViewGraphPair::translation_second_from_first() const {
  return translation_second_from_first_;
}

Eigen::Vector3d& ViewGraphPair::translation_second_from_first() {
  return translation_second_from_first_;
}

void ViewGraphPair::set_translation_second_from_first(
    const Eigen::Vector3d& translation_second_from_first) {
  translation_second_from_first_ = translation_second_from_first;
}

bool ViewGraphPair::is_valid() const {
  return is_valid_;
}

void ViewGraphPair::set_is_valid(bool is_valid) {
  is_valid_ = is_valid;
}

bool ViewGraph::IsValid() const {
  if (camera_has_prior_focal_length_.size() != cameras_.size()) {
    return false;
  }
  for (const auto& image : images_) {
    if (image.camera_index() >= cameras_.size()) {
      return false;
    }
  }
  for (const auto& pair : pairs_) {
    if (pair.first_image() >= images_.size() || pair.second_image() >= images_.size() ||
        pair.first_image() == pair.second_image()) {
      return false;
    }
  }
  return true;
}

std::size_t ViewGraph::ValidPairCount() const {
  std::size_t count = 0;
  for (const auto& pair : pairs_) {
    if (pair.is_valid()) {
      ++count;
    }
  }
  return count;
}

const std::vector<frame::SparseCamera>& ViewGraph::cameras() const {
  return cameras_;
}

std::vector<frame::SparseCamera>& ViewGraph::cameras() {
  return cameras_;
}

void ViewGraph::set_cameras(const std::vector<frame::SparseCamera>& cameras) {
  cameras_ = cameras;
}

const std::vector<std::uint8_t>& ViewGraph::camera_has_prior_focal_length() const {
  return camera_has_prior_focal_length_;
}

std::vector<std::uint8_t>& ViewGraph::camera_has_prior_focal_length() {
  return camera_has_prior_focal_length_;
}

void ViewGraph::set_camera_has_prior_focal_length(
    const std::vector<std::uint8_t>& camera_has_prior_focal_length) {
  camera_has_prior_focal_length_ = camera_has_prior_focal_length;
}

const std::vector<ViewGraphImage>& ViewGraph::images() const {
  return images_;
}

std::vector<ViewGraphImage>& ViewGraph::images() {
  return images_;
}

void ViewGraph::set_images(const std::vector<ViewGraphImage>& images) {
  images_ = images;
}

const std::vector<ViewGraphPair>& ViewGraph::pairs() const {
  return pairs_;
}

std::vector<ViewGraphPair>& ViewGraph::pairs() {
  return pairs_;
}

void ViewGraph::set_pairs(const std::vector<ViewGraphPair>& pairs) {
  pairs_ = pairs;
}

}  // namespace phase::domain::sfm
