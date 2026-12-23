#include "domain/sfm/track_set.h"

namespace phase::domain::sfm {

bool TrackSet::IsValid() const {
  const std::size_t observation_count = image_indices_.size();
  if (feature_indices_.size() != observation_count ||
      static_cast<std::size_t>(positions_.rows()) != observation_count) {
    return false;
  }
  if (track_offsets_.empty()) {
    return observation_count == 0;
  }
  if (track_offsets_.front() != 0 || track_offsets_.back() != observation_count) {
    return false;
  }
  for (std::size_t track = 1; track < track_offsets_.size(); ++track) {
    if (track_offsets_[track] < track_offsets_[track - 1]) {
      return false;
    }
  }
  return true;
}

std::size_t TrackSet::TrackCount() const {
  return track_offsets_.empty() ? 0 : track_offsets_.size() - 1;
}

std::size_t TrackSet::ObservationCount() const {
  return image_indices_.size();
}

const std::vector<std::uint32_t>& TrackSet::image_indices() const {
  return image_indices_;
}

std::vector<std::uint32_t>& TrackSet::image_indices() {
  return image_indices_;
}

void TrackSet::set_image_indices(const std::vector<std::uint32_t>& image_indices) {
  image_indices_ = image_indices;
}

const std::vector<std::uint32_t>& TrackSet::feature_indices() const {
  return feature_indices_;
}

std::vector<std::uint32_t>& TrackSet::feature_indices() {
  return feature_indices_;
}

void TrackSet::set_feature_indices(const std::vector<std::uint32_t>& feature_indices) {
  feature_indices_ = feature_indices;
}

const Eigen::Matrix<float, Eigen::Dynamic, 2>& TrackSet::positions() const {
  return positions_;
}

Eigen::Matrix<float, Eigen::Dynamic, 2>& TrackSet::positions() {
  return positions_;
}

void TrackSet::set_positions(const Eigen::Matrix<float, Eigen::Dynamic, 2>& positions) {
  positions_ = positions;
}

const std::vector<std::uint32_t>& TrackSet::track_offsets() const {
  return track_offsets_;
}

std::vector<std::uint32_t>& TrackSet::track_offsets() {
  return track_offsets_;
}

void TrackSet::set_track_offsets(const std::vector<std::uint32_t>& track_offsets) {
  track_offsets_ = track_offsets;
}

}  // namespace phase::domain::sfm
