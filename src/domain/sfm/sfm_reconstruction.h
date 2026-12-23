#ifndef DOMAIN_SFM_SFM_RECONSTRUCTION_H_
#define DOMAIN_SFM_SFM_RECONSTRUCTION_H_

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "domain/frame/sparse_model.h"
#include "domain/sfm/track_set.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::sfm {

class SfmReconstruction {
 public:
  bool IsValid() const;
  std::size_t ImageCount() const;
  std::size_t RegisteredImageCount() const;
  std::size_t PointCount() const;

  const std::vector<frame::SparseCamera>& cameras() const;
  std::vector<frame::SparseCamera>& cameras();
  void set_cameras(const std::vector<frame::SparseCamera>& cameras);
  const std::vector<std::uint32_t>& image_ids() const;
  std::vector<std::uint32_t>& image_ids();
  void set_image_ids(const std::vector<std::uint32_t>& image_ids);
  const std::vector<std::string>& image_names() const;
  std::vector<std::string>& image_names();
  void set_image_names(const std::vector<std::string>& image_names);
  const std::vector<std::uint32_t>& image_camera_indices() const;
  std::vector<std::uint32_t>& image_camera_indices();
  void set_image_camera_indices(const std::vector<std::uint32_t>& image_camera_indices);
  const std::vector<std::uint8_t>& is_registered() const;
  std::vector<std::uint8_t>& is_registered();
  void set_is_registered(const std::vector<std::uint8_t>& is_registered);
  const std::vector<Eigen::Matrix3d>& rotations_camera_from_world() const;
  std::vector<Eigen::Matrix3d>& rotations_camera_from_world();
  void set_rotations_camera_from_world(
      const std::vector<Eigen::Matrix3d>& rotations_camera_from_world);
  const Eigen::Matrix<double, Eigen::Dynamic, 3>& translations_camera_from_world() const;
  Eigen::Matrix<double, Eigen::Dynamic, 3>& translations_camera_from_world();
  void set_translations_camera_from_world(
      const Eigen::Matrix<double, Eigen::Dynamic, 3>& translations_camera_from_world);
  const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_positions() const;
  Eigen::Matrix<double, Eigen::Dynamic, 3>& point_positions();
  void set_point_positions(const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_positions);
  const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& point_colors() const;
  Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& point_colors();
  void set_point_colors(const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& point_colors);
  const Eigen::VectorXd& point_errors() const;
  Eigen::VectorXd& point_errors();
  void set_point_errors(const Eigen::VectorXd& point_errors);
  const TrackSet& tracks() const;
  TrackSet& tracks();
  void set_tracks(const TrackSet& tracks);

 private:
  std::vector<frame::SparseCamera> cameras_;
  std::vector<std::uint32_t> image_ids_;
  std::vector<std::string> image_names_;
  std::vector<std::uint32_t> image_camera_indices_;
  std::vector<std::uint8_t> is_registered_;
  std::vector<Eigen::Matrix3d> rotations_camera_from_world_;
  Eigen::Matrix<double, Eigen::Dynamic, 3> translations_camera_from_world_;
  Eigen::Matrix<double, Eigen::Dynamic, 3> point_positions_;
  Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> point_colors_;
  Eigen::VectorXd point_errors_;
  TrackSet tracks_;
};

}  // namespace phase::domain::sfm

#endif  // DOMAIN_SFM_SFM_RECONSTRUCTION_H_
