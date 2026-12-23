#include "domain/geometry/point_views.h"

#include <cmath>
#include <cstddef>

namespace phase::domain::geometry {

Eigen::Index PointViews::size() const {
  if (track_lengths_.size() > 0) {
    return track_lengths_.size();
  }
  if (errors_.size() > 0) {
    return errors_.size();
  }
  return static_cast<Eigen::Index>(point_ids_.size());
}

bool PointViews::IsValid() const {
  return IsValidFor(size());
}

bool PointViews::IsValidFor(Eigen::Index point_count) const {
  const std::size_t count = static_cast<std::size_t>(point_count);
  if ((!point_ids_.empty() && point_ids_.size() != count) ||
      (errors_.size() != 0 && errors_.size() != point_count) ||
      (track_lengths_.size() != 0 && track_lengths_.size() != point_count) ||
      !std::isfinite(spacing_) || spacing_ < 0.0f) {
    return false;
  }
  if (track_lengths_.size() > 0 && track_lengths_.minCoeff() < 0) {
    return false;
  }
  if (track_views_.size() == 0) {
    return true;
  }
  return track_lengths_.size() == point_count &&
         track_lengths_.cast<Eigen::Index>().sum() == track_views_.size() &&
         track_views_.minCoeff() >= kUnknownView_;
}

bool PointViews::HasTracks() const {
  return track_views_.size() > 0 && track_lengths_.size() > 0 &&
         track_lengths_.cast<Eigen::Index>().sum() == track_views_.size();
}

Eigen::VectorXi PointViews::FirstViews() const {
  Eigen::VectorXi views = Eigen::VectorXi::Constant(size(), kUnknownView_);
  if (!HasTracks()) {
    return views;
  }
  Eigen::Index entry = 0;
  for (Eigen::Index row = 0; row < track_lengths_.size(); ++row) {
    if (track_lengths_(row) > 0) {
      views(row) = track_views_(entry);
    }
    entry += track_lengths_(row);
  }
  return views;
}

void PointViews::SetSingleViews(const Eigen::VectorXi& views) {
  track_lengths_ = Eigen::VectorXi::Ones(views.size());
  track_views_ = views;
}

const std::vector<std::uint64_t>& PointViews::point_ids() const {
  return point_ids_;
}

std::vector<std::uint64_t>& PointViews::point_ids() {
  return point_ids_;
}

void PointViews::set_point_ids(const std::vector<std::uint64_t>& point_ids) {
  point_ids_ = point_ids;
}

const Eigen::VectorXf& PointViews::errors() const {
  return errors_;
}

Eigen::VectorXf& PointViews::errors() {
  return errors_;
}

void PointViews::set_errors(const Eigen::VectorXf& errors) {
  errors_ = errors;
}

const Eigen::VectorXi& PointViews::track_lengths() const {
  return track_lengths_;
}

Eigen::VectorXi& PointViews::track_lengths() {
  return track_lengths_;
}

void PointViews::set_track_lengths(const Eigen::VectorXi& track_lengths) {
  track_lengths_ = track_lengths;
}

const Eigen::VectorXi& PointViews::track_views() const {
  return track_views_;
}

Eigen::VectorXi& PointViews::track_views() {
  return track_views_;
}

void PointViews::set_track_views(const Eigen::VectorXi& track_views) {
  track_views_ = track_views;
}

float PointViews::spacing() const {
  return spacing_;
}

void PointViews::set_spacing(float spacing) {
  spacing_ = spacing;
}

}  // namespace phase::domain::geometry
