#include "core/geometry/structure_from_motion/observation_filter_calculator.h"

#include <cmath>
#include <numbers>
#include <optional>

#include "core/geometry/structure_from_motion/camera_frame_point_calculator.h"
#include "core/geometry/structure_from_motion/observation_ray_calculator.h"

namespace phase::core::geometry {

double ObservationFilterOptions::max_angle_degrees() const {
  return max_angle_degrees_;
}

void ObservationFilterOptions::set_max_angle_degrees(double max_angle_degrees) {
  max_angle_degrees_ = max_angle_degrees;
}

double ObservationFilterOptions::max_normalized_error() const {
  return max_normalized_error_;
}

void ObservationFilterOptions::set_max_normalized_error(double max_normalized_error) {
  max_normalized_error_ = max_normalized_error;
}

double ObservationFilterOptions::min_triangulation_angle_degrees() const {
  return min_triangulation_angle_degrees_;
}

void ObservationFilterOptions::set_min_triangulation_angle_degrees(
    double min_triangulation_angle_degrees) {
  min_triangulation_angle_degrees_ = min_triangulation_angle_degrees;
}

std::size_t ObservationFilterOptions::min_track_length() const {
  return min_track_length_;
}

void ObservationFilterOptions::set_min_track_length(std::size_t min_track_length) {
  min_track_length_ = min_track_length;
}

std::size_t ObservationFilterOptions::min_image_observation_count() const {
  return min_image_observation_count_;
}

void ObservationFilterOptions::set_min_image_observation_count(
    std::size_t min_image_observation_count) {
  min_image_observation_count_ = min_image_observation_count;
}

std::optional<domain::sfm::SfmReconstruction> ObservationFilterCalculator::Run(
    const domain::sfm::SfmReconstruction& reconstruction, const ObservationFilterOptions& options) {
  const std::optional<Rays> rays = ObservationRayCalculator::Run(reconstruction);
  if (!rays) {
    return std::nullopt;
  }
  std::vector<std::uint8_t> is_kept = SelectObservations(reconstruction, *rays, options);
  if (options.min_triangulation_angle_degrees() > 0.0) {
    RejectNarrowTracks(reconstruction, *rays, options.min_triangulation_angle_degrees(), &is_kept);
  }
  if (options.min_image_observation_count() > 0) {
    RejectSparseImages(reconstruction, options.min_image_observation_count(), &is_kept);
  }
  return KeepObservations(reconstruction, is_kept, options.min_track_length());
}

std::vector<std::uint8_t> ObservationFilterCalculator::SelectObservations(
    const domain::sfm::SfmReconstruction& reconstruction, const Rays& rays,
    const ObservationFilterOptions& options) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  const Eigen::Matrix<double, Eigen::Dynamic, 3>& points = reconstruction.point_positions();
  std::vector<std::uint8_t> is_kept(tracks.ObservationCount(), 0);
  for (std::size_t track = 0; track < tracks.TrackCount(); ++track) {
    const Eigen::Vector3d point = points.row(static_cast<Eigen::Index>(track)).transpose();
    for (std::uint32_t observation = tracks.track_offsets()[track];
         observation < tracks.track_offsets()[track + 1]; ++observation) {
      const std::uint32_t image = tracks.image_indices()[observation];
      if (reconstruction.is_registered()[image] == 0) {
        continue;
      }
      const std::optional<Eigen::Vector3d> in_camera =
          CameraFramePointCalculator::Run(reconstruction, image, point);
      is_kept[observation] =
          in_camera && IsWithinLimits(*in_camera, rays.row(observation), options) ? 1 : 0;
    }
  }
  return is_kept;
}

bool ObservationFilterCalculator::IsWithinLimits(const Eigen::Vector3d& in_camera,
                                                 const Eigen::RowVector2d& ray,
                                                 const ObservationFilterOptions& options) {
  if (options.max_angle_degrees() > 0.0) {
    const Eigen::Vector3d direction(ray(0), ray(1), 1.0);
    const double cosine = direction.normalized().dot(in_camera.normalized());
    if (!(cosine > std::cos(options.max_angle_degrees() * std::numbers::pi / 180.0))) {
      return false;
    }
  }
  if (options.max_normalized_error() > 0.0) {
    const Eigen::Vector2d projected = in_camera.head<2>() / in_camera(2);
    if (!((projected - ray.transpose()).norm() < options.max_normalized_error())) {
      return false;
    }
  }
  return true;
}

void ObservationFilterCalculator::RejectNarrowTracks(
    const domain::sfm::SfmReconstruction& reconstruction, const Rays& rays,
    double min_angle_degrees, std::vector<std::uint8_t>* is_kept) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  const double max_cosine = std::cos(min_angle_degrees * std::numbers::pi / 180.0);
  std::vector<Eigen::Vector3d> directions;
  for (std::size_t track = 0; track < tracks.TrackCount(); ++track) {
    directions.clear();
    for (std::uint32_t observation = tracks.track_offsets()[track];
         observation < tracks.track_offsets()[track + 1]; ++observation) {
      if ((*is_kept)[observation] != 0) {
        directions.push_back(
            reconstruction.rotations_camera_from_world()[tracks.image_indices()[observation]]
                .transpose() *
            Eigen::Vector3d(rays(observation, 0), rays(observation, 1), 1.0).normalized());
      }
    }
    if (IsWide(directions, max_cosine)) {
      continue;
    }
    for (std::uint32_t observation = tracks.track_offsets()[track];
         observation < tracks.track_offsets()[track + 1]; ++observation) {
      (*is_kept)[observation] = 0;
    }
  }
}

bool ObservationFilterCalculator::IsWide(const std::vector<Eigen::Vector3d>& directions,
                                         double max_cosine) {
  for (std::size_t first = 0; first < directions.size(); ++first) {
    for (std::size_t second = first + 1; second < directions.size(); ++second) {
      if (directions[first].dot(directions[second]) < max_cosine) {
        return true;
      }
    }
  }
  return false;
}

void ObservationFilterCalculator::RejectSparseImages(
    const domain::sfm::SfmReconstruction& reconstruction, std::size_t min_image_observation_count,
    std::vector<std::uint8_t>* is_kept) {
  const std::vector<std::uint32_t>& image_indices = reconstruction.tracks().image_indices();
  std::vector<std::size_t> observation_counts(reconstruction.ImageCount(), 0);
  for (std::size_t observation = 0; observation < image_indices.size(); ++observation) {
    observation_counts[image_indices[observation]] += (*is_kept)[observation];
  }
  for (std::size_t observation = 0; observation < image_indices.size(); ++observation) {
    if (observation_counts[image_indices[observation]] < min_image_observation_count) {
      (*is_kept)[observation] = 0;
    }
  }
}

domain::sfm::SfmReconstruction ObservationFilterCalculator::KeepObservations(
    const domain::sfm::SfmReconstruction& reconstruction, const std::vector<std::uint8_t>& is_kept,
    std::size_t min_track_length) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  domain::sfm::SfmReconstruction filtered = reconstruction;
  domain::sfm::TrackSet& kept_tracks = filtered.tracks();
  kept_tracks = domain::sfm::TrackSet();
  kept_tracks.track_offsets().push_back(0);
  std::vector<Eigen::Index> kept_observations;
  std::vector<Eigen::Index> kept_points;
  std::vector<std::uint8_t> has_observation(reconstruction.ImageCount(), 0);
  for (std::size_t track = 0; track < tracks.TrackCount(); ++track) {
    std::size_t length = 0;
    for (std::uint32_t observation = tracks.track_offsets()[track];
         observation < tracks.track_offsets()[track + 1]; ++observation) {
      length += is_kept[observation];
    }
    if (length < min_track_length) {
      continue;
    }
    for (std::uint32_t observation = tracks.track_offsets()[track];
         observation < tracks.track_offsets()[track + 1]; ++observation) {
      if (is_kept[observation] == 0) {
        continue;
      }
      kept_tracks.image_indices().push_back(tracks.image_indices()[observation]);
      kept_tracks.feature_indices().push_back(tracks.feature_indices()[observation]);
      kept_observations.push_back(static_cast<Eigen::Index>(observation));
      has_observation[tracks.image_indices()[observation]] = 1;
    }
    kept_points.push_back(static_cast<Eigen::Index>(track));
    kept_tracks.track_offsets().push_back(
        static_cast<std::uint32_t>(kept_tracks.image_indices().size()));
  }
  kept_tracks.positions() = tracks.positions()(kept_observations, Eigen::all);
  filtered.point_positions() = reconstruction.point_positions()(kept_points, Eigen::all);
  for (std::size_t image = 0; image < filtered.ImageCount(); ++image) {
    if (has_observation[image] == 0) {
      filtered.is_registered()[image] = 0;
    }
  }
  return filtered;
}

}  // namespace phase::core::geometry
