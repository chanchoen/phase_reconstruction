#include "domain/splat/splat_contribution_row_data.h"

namespace phase::domain::splat {

bool SplatContributionRowData::HasRayFrames() const {
  return ray_frames_.rows() > 0;
}

bool SplatContributionRowData::HasRowLabels() const {
  return row_labels_.size() > 0;
}

const SplatContributionRowData::RayFrameMatrix& SplatContributionRowData::ray_frames() const {
  return ray_frames_;
}

SplatContributionRowData::RayFrameMatrix& SplatContributionRowData::ray_frames() {
  return ray_frames_;
}

void SplatContributionRowData::set_ray_frames(const RayFrameMatrix& ray_frames) {
  ray_frames_ = ray_frames;
}

const Eigen::Vector4f& SplatContributionRowData::ray_intrinsics() const {
  return ray_intrinsics_;
}

void SplatContributionRowData::set_ray_intrinsics(const Eigen::Vector4f& ray_intrinsics) {
  ray_intrinsics_ = ray_intrinsics;
}

const Eigen::VectorXi& SplatContributionRowData::row_labels() const {
  return row_labels_;
}

Eigen::VectorXi& SplatContributionRowData::row_labels() {
  return row_labels_;
}

void SplatContributionRowData::set_row_labels(const Eigen::VectorXi& row_labels) {
  row_labels_ = row_labels;
}

}  // namespace phase::domain::splat
