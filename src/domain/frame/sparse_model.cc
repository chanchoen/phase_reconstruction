#include "domain/frame/sparse_model.h"

#include <cmath>
#include <cstddef>

namespace phase::domain::frame {

bool SparseCamera::IsValid() const {
  if (width_ == 0 || height_ == 0) {
    return false;
  }
  for (const double value : params_) {
    if (!std::isfinite(value)) {
      return false;
    }
  }
  return true;
}

std::size_t SparseCamera::FocalCount() const {
  switch (model_) {
    case SparseCameraModel::kSimplePinhole:
    case SparseCameraModel::kSimpleRadial:
    case SparseCameraModel::kSimpleRadialFisheye:
    case SparseCameraModel::kRadial:
    case SparseCameraModel::kRadialFisheye:
      return 1;
    default:
      return 2;
  }
}

std::size_t SparseCamera::DistortionCoefficientCount() const {
  switch (model_) {
    case SparseCameraModel::kSimpleRadial:
    case SparseCameraModel::kSimpleRadialFisheye:
      return 1;
    case SparseCameraModel::kRadial:
    case SparseCameraModel::kRadialFisheye:
      return 2;
    case SparseCameraModel::kOpencv:
    case SparseCameraModel::kOpencvFisheye:
      return 4;
    case SparseCameraModel::kFullOpencv:
      return 8;
    default:
      return 0;
  }
}

bool SparseCamera::IsPinholeFamily() const {
  switch (model_) {
    case SparseCameraModel::kSimplePinhole:
    case SparseCameraModel::kPinhole:
    case SparseCameraModel::kSimpleRadial:
    case SparseCameraModel::kRadial:
    case SparseCameraModel::kOpencv:
      return true;
    default:
      return false;
  }
}

double SparseCamera::MeanFocalLength() const {
  return 0.5 * (params_[0] + params_[FocalCount() - 1]);
}

std::uint32_t SparseCamera::camera_id() const {
  return camera_id_;
}

void SparseCamera::set_camera_id(std::uint32_t camera_id) {
  camera_id_ = camera_id;
}

SparseCameraModel SparseCamera::model() const {
  return model_;
}

void SparseCamera::set_model(SparseCameraModel model) {
  model_ = model;
}

std::uint64_t SparseCamera::width() const {
  return width_;
}

void SparseCamera::set_width(std::uint64_t width) {
  width_ = width;
}

std::uint64_t SparseCamera::height() const {
  return height_;
}

void SparseCamera::set_height(std::uint64_t height) {
  height_ = height;
}

const std::vector<double>& SparseCamera::params() const {
  return params_;
}

std::vector<double>& SparseCamera::params() {
  return params_;
}

void SparseCamera::set_params(const std::vector<double>& params) {
  params_ = params;
}

bool SparseImage::IsValid() const {
  return quaternion_camera_from_world_.allFinite() &&
         quaternion_camera_from_world_.squaredNorm() > 0.0 &&
         translation_camera_from_world_.allFinite();
}

std::uint32_t SparseImage::image_id() const {
  return image_id_;
}

void SparseImage::set_image_id(std::uint32_t image_id) {
  image_id_ = image_id;
}

std::uint32_t SparseImage::camera_id() const {
  return camera_id_;
}

void SparseImage::set_camera_id(std::uint32_t camera_id) {
  camera_id_ = camera_id;
}

const std::string& SparseImage::name() const {
  return name_;
}

void SparseImage::set_name(const std::string& name) {
  name_ = name;
}

const Eigen::Vector4d& SparseImage::quaternion_camera_from_world() const {
  return quaternion_camera_from_world_;
}

Eigen::Vector4d& SparseImage::quaternion_camera_from_world() {
  return quaternion_camera_from_world_;
}

void SparseImage::set_quaternion_camera_from_world(
    const Eigen::Vector4d& quaternion_camera_from_world) {
  quaternion_camera_from_world_ = quaternion_camera_from_world;
}

const Eigen::Vector3d& SparseImage::translation_camera_from_world() const {
  return translation_camera_from_world_;
}

Eigen::Vector3d& SparseImage::translation_camera_from_world() {
  return translation_camera_from_world_;
}

void SparseImage::set_translation_camera_from_world(
    const Eigen::Vector3d& translation_camera_from_world) {
  translation_camera_from_world_ = translation_camera_from_world;
}

Eigen::Index SparseModel::size() const {
  return point_positions_.rows();
}

bool SparseModel::IsValid() const {
  for (const auto& camera : cameras_) {
    if (camera.first != camera.second.camera_id() || !camera.second.IsValid()) {
      return false;
    }
  }
  for (const auto& image : images_) {
    if (!image.IsValid()) {
      return false;
    }
  }
  const Eigen::Index count = point_positions_.rows();
  const std::size_t size = static_cast<std::size_t>(count);
  return (count == 0 || point_positions_.cols() == 3) && point_colors_.rows() == count &&
         point_errors_.size() == count &&
         (point_track_lengths_.size() == 0 || point_track_lengths_.size() == count) &&
         (point_ids_.empty() || point_ids_.size() == size) &&
         (point_track_image_ids_.empty() || HasTrackImageIds());
}

bool SparseModel::HasTrackImageIds() const {
  if (point_track_image_ids_.empty() || point_track_lengths_.size() != point_positions_.rows()) {
    return false;
  }
  std::size_t observation_count = 0;
  for (Eigen::Index row = 0; row < point_track_lengths_.size(); ++row) {
    if (point_track_lengths_(row) < 0) {
      return false;
    }
    observation_count += static_cast<std::size_t>(point_track_lengths_(row));
  }
  return observation_count == point_track_image_ids_.size();
}

const std::map<std::uint32_t, SparseCamera>& SparseModel::cameras() const {
  return cameras_;
}

std::map<std::uint32_t, SparseCamera>& SparseModel::cameras() {
  return cameras_;
}

void SparseModel::set_cameras(const std::map<std::uint32_t, SparseCamera>& cameras) {
  cameras_ = cameras;
}

const std::vector<SparseImage>& SparseModel::images() const {
  return images_;
}

std::vector<SparseImage>& SparseModel::images() {
  return images_;
}

void SparseModel::set_images(const std::vector<SparseImage>& images) {
  images_ = images;
}

const std::vector<std::uint64_t>& SparseModel::point_ids() const {
  return point_ids_;
}

std::vector<std::uint64_t>& SparseModel::point_ids() {
  return point_ids_;
}

void SparseModel::set_point_ids(const std::vector<std::uint64_t>& point_ids) {
  point_ids_ = point_ids;
}

const Eigen::MatrixXf& SparseModel::point_positions() const {
  return point_positions_;
}

Eigen::MatrixXf& SparseModel::point_positions() {
  return point_positions_;
}

void SparseModel::set_point_positions(const Eigen::MatrixXf& point_positions) {
  point_positions_ = point_positions;
}

const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& SparseModel::point_colors() const {
  return point_colors_;
}

Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& SparseModel::point_colors() {
  return point_colors_;
}

void SparseModel::set_point_colors(
    const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& point_colors) {
  point_colors_ = point_colors;
}

const Eigen::VectorXf& SparseModel::point_errors() const {
  return point_errors_;
}

Eigen::VectorXf& SparseModel::point_errors() {
  return point_errors_;
}

void SparseModel::set_point_errors(const Eigen::VectorXf& point_errors) {
  point_errors_ = point_errors;
}

const Eigen::VectorXi& SparseModel::point_track_lengths() const {
  return point_track_lengths_;
}

Eigen::VectorXi& SparseModel::point_track_lengths() {
  return point_track_lengths_;
}

void SparseModel::set_point_track_lengths(const Eigen::VectorXi& point_track_lengths) {
  point_track_lengths_ = point_track_lengths;
}

const std::vector<std::uint32_t>& SparseModel::point_track_image_ids() const {
  return point_track_image_ids_;
}

std::vector<std::uint32_t>& SparseModel::point_track_image_ids() {
  return point_track_image_ids_;
}

void SparseModel::set_point_track_image_ids(
    const std::vector<std::uint32_t>& point_track_image_ids) {
  point_track_image_ids_ = point_track_image_ids;
}

const std::vector<std::uint32_t>& SparseModel::skipped_camera_ids() const {
  return skipped_camera_ids_;
}

std::vector<std::uint32_t>& SparseModel::skipped_camera_ids() {
  return skipped_camera_ids_;
}

void SparseModel::set_skipped_camera_ids(const std::vector<std::uint32_t>& skipped_camera_ids) {
  skipped_camera_ids_ = skipped_camera_ids;
}

const std::vector<std::uint32_t>& SparseModel::skipped_image_ids() const {
  return skipped_image_ids_;
}

std::vector<std::uint32_t>& SparseModel::skipped_image_ids() {
  return skipped_image_ids_;
}

void SparseModel::set_skipped_image_ids(const std::vector<std::uint32_t>& skipped_image_ids) {
  skipped_image_ids_ = skipped_image_ids;
}

const std::map<std::uint32_t, std::string>& SparseModel::skipped_camera_models() const {
  return skipped_camera_models_;
}

std::map<std::uint32_t, std::string>& SparseModel::skipped_camera_models() {
  return skipped_camera_models_;
}

void SparseModel::set_skipped_camera_models(
    const std::map<std::uint32_t, std::string>& skipped_camera_models) {
  skipped_camera_models_ = skipped_camera_models;
}

const std::vector<SparseImage>& SparseModel::skipped_images() const {
  return skipped_images_;
}

std::vector<SparseImage>& SparseModel::skipped_images() {
  return skipped_images_;
}

void SparseModel::set_skipped_images(const std::vector<SparseImage>& skipped_images) {
  skipped_images_ = skipped_images;
}

}  // namespace phase::domain::frame
