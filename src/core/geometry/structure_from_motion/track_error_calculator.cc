#include "core/geometry/structure_from_motion/track_error_calculator.h"

#include <cstdint>
#include <vector>

#include "core/geometry/structure_from_motion/camera_frame_point_calculator.h"
#include "core/geometry/structure_from_motion/observation_ray_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::VectorXd> TrackErrorCalculator::Run(
    const domain::sfm::SfmReconstruction& reconstruction) {
  const std::optional<Rays> rays = ObservationRayCalculator::Run(reconstruction);
  if (!rays.has_value()) {
    return std::nullopt;
  }
  const std::size_t track_count = reconstruction.tracks().TrackCount();
  Eigen::VectorXd errors(static_cast<Eigen::Index>(track_count));
  for (std::size_t track = 0; track < track_count; ++track) {
    errors(static_cast<Eigen::Index>(track)) =
        CalculateMeanPixelError(reconstruction, *rays, track);
  }
  return errors;
}

double TrackErrorCalculator::CalculateMeanPixelError(
    const domain::sfm::SfmReconstruction& reconstruction, const Rays& rays, std::size_t track) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  const std::vector<std::uint32_t>& image_indices = tracks.image_indices();
  const Eigen::Vector3d point =
      reconstruction.point_positions().row(static_cast<Eigen::Index>(track)).transpose();
  double sum = 0.0;
  std::size_t count = 0;
  for (std::uint32_t observation = tracks.track_offsets()[track];
       observation < tracks.track_offsets()[track + 1]; ++observation) {
    const std::uint32_t image = image_indices[observation];
    if (reconstruction.is_registered()[image] == 0) {
      continue;
    }
    const std::optional<Eigen::Vector3d> in_camera =
        CameraFramePointCalculator::Run(reconstruction, image, point);
    if (!in_camera) {
      continue;
    }
    const double focal_length =
        reconstruction.cameras()[reconstruction.image_camera_indices()[image]].params()[0];
    sum += focal_length *
           (in_camera->head<2>() / (*in_camera)(2) - rays.row(observation).transpose()).norm();
    ++count;
  }
  return count > 0 ? sum / static_cast<double>(count) : 0.0;
}

}  // namespace phase::core::geometry
