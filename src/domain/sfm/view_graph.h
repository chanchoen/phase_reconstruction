#ifndef DOMAIN_SFM_VIEW_GRAPH_H_
#define DOMAIN_SFM_VIEW_GRAPH_H_

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "domain/frame/sparse_model.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::sfm {

enum class TwoViewConfiguration {
  kUndefined = 0,
  kDegenerate = 1,
  kCalibrated = 2,
  kUncalibrated = 3,
  kPlanar = 4,
  kPanoramic = 5,
  kPlanarOrPanoramic = 6,
  kWatermark = 7,
  kMultiple = 8,
};

class ViewGraphImage {
 public:
  std::uint32_t image_id() const;
  void set_image_id(std::uint32_t image_id);
  const std::string& name() const;
  void set_name(const std::string& name);
  std::size_t camera_index() const;
  void set_camera_index(std::size_t camera_index);
  const Eigen::Matrix<float, Eigen::Dynamic, 2>& keypoints() const;
  Eigen::Matrix<float, Eigen::Dynamic, 2>& keypoints();
  void set_keypoints(const Eigen::Matrix<float, Eigen::Dynamic, 2>& keypoints);

 private:
  std::uint32_t image_id_ = 0;
  std::string name_;
  std::size_t camera_index_ = 0;
  Eigen::Matrix<float, Eigen::Dynamic, 2> keypoints_;
};

class ViewGraphPair {
 public:
  std::size_t MatchCount() const;

  std::size_t first_image() const;
  void set_first_image(std::size_t first_image);
  std::size_t second_image() const;
  void set_second_image(std::size_t second_image);
  TwoViewConfiguration configuration() const;
  void set_configuration(TwoViewConfiguration configuration);
  const Eigen::Matrix3d& fundamental() const;
  Eigen::Matrix3d& fundamental();
  void set_fundamental(const Eigen::Matrix3d& fundamental);
  const Eigen::Matrix3d& essential() const;
  Eigen::Matrix3d& essential();
  void set_essential(const Eigen::Matrix3d& essential);
  const Eigen::Matrix3d& homography() const;
  Eigen::Matrix3d& homography();
  void set_homography(const Eigen::Matrix3d& homography);
  const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& matches() const;
  Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& matches();
  void set_matches(const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& matches);
  const Eigen::Matrix3d& rotation_second_from_first() const;
  Eigen::Matrix3d& rotation_second_from_first();
  void set_rotation_second_from_first(const Eigen::Matrix3d& rotation_second_from_first);
  const Eigen::Vector3d& translation_second_from_first() const;
  Eigen::Vector3d& translation_second_from_first();
  void set_translation_second_from_first(const Eigen::Vector3d& translation_second_from_first);
  bool is_valid() const;
  void set_is_valid(bool is_valid);

 private:
  std::size_t first_image_ = 0;
  std::size_t second_image_ = 0;
  TwoViewConfiguration configuration_ = TwoViewConfiguration::kUndefined;
  Eigen::Matrix3d fundamental_ = Eigen::Matrix3d::Zero();
  Eigen::Matrix3d essential_ = Eigen::Matrix3d::Zero();
  Eigen::Matrix3d homography_ = Eigen::Matrix3d::Zero();
  Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2> matches_;
  Eigen::Matrix3d rotation_second_from_first_ = Eigen::Matrix3d::Identity();
  Eigen::Vector3d translation_second_from_first_ = Eigen::Vector3d::Zero();
  bool is_valid_ = true;
};

class ViewGraph {
 public:
  bool IsValid() const;
  std::size_t ValidPairCount() const;

  const std::vector<frame::SparseCamera>& cameras() const;
  std::vector<frame::SparseCamera>& cameras();
  void set_cameras(const std::vector<frame::SparseCamera>& cameras);
  const std::vector<std::uint8_t>& camera_has_prior_focal_length() const;
  std::vector<std::uint8_t>& camera_has_prior_focal_length();
  void set_camera_has_prior_focal_length(
      const std::vector<std::uint8_t>& camera_has_prior_focal_length);
  const std::vector<ViewGraphImage>& images() const;
  std::vector<ViewGraphImage>& images();
  void set_images(const std::vector<ViewGraphImage>& images);
  const std::vector<ViewGraphPair>& pairs() const;
  std::vector<ViewGraphPair>& pairs();
  void set_pairs(const std::vector<ViewGraphPair>& pairs);

 private:
  std::vector<frame::SparseCamera> cameras_;
  std::vector<std::uint8_t> camera_has_prior_focal_length_;
  std::vector<ViewGraphImage> images_;
  std::vector<ViewGraphPair> pairs_;
};

}  // namespace phase::domain::sfm

#endif  // DOMAIN_SFM_VIEW_GRAPH_H_
