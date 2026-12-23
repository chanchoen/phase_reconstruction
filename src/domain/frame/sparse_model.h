#ifndef DOMAIN_FRAME_SPARSE_MODEL_H_
#define DOMAIN_FRAME_SPARSE_MODEL_H_

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::frame {

enum class SparseCameraModel {
  kSimplePinhole = 0,
  kPinhole = 1,
  kSimpleRadial = 2,
  kRadial = 3,
  kOpencv = 4,
  kOpencvFisheye = 5,
  kFullOpencv = 6,
  kSimpleRadialFisheye = 8,
  kRadialFisheye = 9,
};

class SparseCamera {
 public:
  static constexpr std::size_t kPrincipalPointValueCount_ = 2;

  bool IsValid() const;
  std::size_t FocalCount() const;
  std::size_t DistortionCoefficientCount() const;
  bool IsPinholeFamily() const;
  double MeanFocalLength() const;

  std::uint32_t camera_id() const;
  void set_camera_id(std::uint32_t camera_id);
  SparseCameraModel model() const;
  void set_model(SparseCameraModel model);
  std::uint64_t width() const;
  void set_width(std::uint64_t width);
  std::uint64_t height() const;
  void set_height(std::uint64_t height);
  const std::vector<double>& params() const;
  std::vector<double>& params();
  void set_params(const std::vector<double>& params);

 private:
  std::uint32_t camera_id_ = 0;
  SparseCameraModel model_ = SparseCameraModel::kPinhole;
  std::uint64_t width_ = 0;
  std::uint64_t height_ = 0;
  std::vector<double> params_;
};

class SparseImage {
 public:
  bool IsValid() const;

  std::uint32_t image_id() const;
  void set_image_id(std::uint32_t image_id);
  std::uint32_t camera_id() const;
  void set_camera_id(std::uint32_t camera_id);
  const std::string& name() const;
  void set_name(const std::string& name);
  const Eigen::Vector4d& quaternion_camera_from_world() const;
  Eigen::Vector4d& quaternion_camera_from_world();
  void set_quaternion_camera_from_world(const Eigen::Vector4d& quaternion_camera_from_world);
  const Eigen::Vector3d& translation_camera_from_world() const;
  Eigen::Vector3d& translation_camera_from_world();
  void set_translation_camera_from_world(const Eigen::Vector3d& translation_camera_from_world);

 private:
  std::uint32_t image_id_ = 0;
  std::uint32_t camera_id_ = 0;
  std::string name_;
  Eigen::Vector4d quaternion_camera_from_world_ = Eigen::Vector4d(1.0, 0.0, 0.0, 0.0);
  Eigen::Vector3d translation_camera_from_world_ = Eigen::Vector3d::Zero();
};

class SparseModel {
 public:
  Eigen::Index size() const;
  bool IsValid() const;
  bool HasTrackImageIds() const;

  const std::map<std::uint32_t, SparseCamera>& cameras() const;
  std::map<std::uint32_t, SparseCamera>& cameras();
  void set_cameras(const std::map<std::uint32_t, SparseCamera>& cameras);
  const std::vector<SparseImage>& images() const;
  std::vector<SparseImage>& images();
  void set_images(const std::vector<SparseImage>& images);
  const std::vector<std::uint64_t>& point_ids() const;
  std::vector<std::uint64_t>& point_ids();
  void set_point_ids(const std::vector<std::uint64_t>& point_ids);
  const Eigen::MatrixXf& point_positions() const;
  Eigen::MatrixXf& point_positions();
  void set_point_positions(const Eigen::MatrixXf& point_positions);
  const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& point_colors() const;
  Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& point_colors();
  void set_point_colors(const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& point_colors);
  const Eigen::VectorXf& point_errors() const;
  Eigen::VectorXf& point_errors();
  void set_point_errors(const Eigen::VectorXf& point_errors);
  const Eigen::VectorXi& point_track_lengths() const;
  Eigen::VectorXi& point_track_lengths();
  void set_point_track_lengths(const Eigen::VectorXi& point_track_lengths);
  const std::vector<std::uint32_t>& point_track_image_ids() const;
  std::vector<std::uint32_t>& point_track_image_ids();
  void set_point_track_image_ids(const std::vector<std::uint32_t>& point_track_image_ids);
  const std::vector<std::uint32_t>& skipped_camera_ids() const;
  std::vector<std::uint32_t>& skipped_camera_ids();
  void set_skipped_camera_ids(const std::vector<std::uint32_t>& skipped_camera_ids);
  const std::vector<std::uint32_t>& skipped_image_ids() const;
  std::vector<std::uint32_t>& skipped_image_ids();
  void set_skipped_image_ids(const std::vector<std::uint32_t>& skipped_image_ids);
  const std::map<std::uint32_t, std::string>& skipped_camera_models() const;
  std::map<std::uint32_t, std::string>& skipped_camera_models();
  void set_skipped_camera_models(const std::map<std::uint32_t, std::string>& skipped_camera_models);
  const std::vector<SparseImage>& skipped_images() const;
  std::vector<SparseImage>& skipped_images();
  void set_skipped_images(const std::vector<SparseImage>& skipped_images);

 private:
  std::map<std::uint32_t, SparseCamera> cameras_;
  std::vector<SparseImage> images_;
  std::vector<std::uint64_t> point_ids_;
  Eigen::MatrixXf point_positions_;
  Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> point_colors_;
  Eigen::VectorXf point_errors_;
  Eigen::VectorXi point_track_lengths_;
  std::vector<std::uint32_t> point_track_image_ids_;
  std::vector<std::uint32_t> skipped_camera_ids_;
  std::vector<std::uint32_t> skipped_image_ids_;
  std::map<std::uint32_t, std::string> skipped_camera_models_;
  std::vector<SparseImage> skipped_images_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_SPARSE_MODEL_H_
