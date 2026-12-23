#ifndef DOMAIN_SPLAT_SPLAT_CONTRIBUTION_ROW_DATA_H_
#define DOMAIN_SPLAT_SPLAT_CONTRIBUTION_ROW_DATA_H_

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::splat {

class SplatContributionRowData {
 public:
  static constexpr int kRayFrameSize_ = 9;
  using RayFrameMatrix = Eigen::Matrix<float, Eigen::Dynamic, kRayFrameSize_, Eigen::RowMajor>;

  bool HasRayFrames() const;
  bool HasRowLabels() const;

  const RayFrameMatrix& ray_frames() const;
  RayFrameMatrix& ray_frames();
  void set_ray_frames(const RayFrameMatrix& ray_frames);
  const Eigen::Vector4f& ray_intrinsics() const;
  void set_ray_intrinsics(const Eigen::Vector4f& ray_intrinsics);
  const Eigen::VectorXi& row_labels() const;
  Eigen::VectorXi& row_labels();
  void set_row_labels(const Eigen::VectorXi& row_labels);

 private:
  RayFrameMatrix ray_frames_;
  Eigen::Vector4f ray_intrinsics_ = Eigen::Vector4f::Zero();
  Eigen::VectorXi row_labels_;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_SPLAT_CONTRIBUTION_ROW_DATA_H_
