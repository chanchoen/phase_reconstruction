#include "core/geometry/structure_from_motion/observation_ray_calculator.h"

#include <cstdint>

#include "core/geometry/structure_from_motion/normalized_keypoint_calculator.h"

namespace phase::core::geometry {

std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> ObservationRayCalculator::Run(
    const domain::sfm::SfmReconstruction& reconstruction) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  Eigen::Matrix<double, Eigen::Dynamic, 2> rays(
      static_cast<Eigen::Index>(tracks.ObservationCount()), 2);
  for (std::size_t camera = 0; camera < reconstruction.cameras().size(); ++camera) {
    const std::vector<Eigen::Index> members = CollectCameraObservations(reconstruction, camera);
    const std::optional<Eigen::Matrix<double, Eigen::Dynamic, 2>> normalized =
        NormalizedKeypointCalculator::Run(reconstruction.cameras()[camera],
                                          tracks.positions()(members, Eigen::all));
    if (!normalized) {
      return std::nullopt;
    }
    rays(members, Eigen::all) = *normalized;
  }
  return rays;
}

std::vector<Eigen::Index> ObservationRayCalculator::CollectCameraObservations(
    const domain::sfm::SfmReconstruction& reconstruction, std::size_t camera) {
  const std::vector<std::uint32_t>& image_indices = reconstruction.tracks().image_indices();
  const std::vector<std::uint32_t>& camera_of_image = reconstruction.image_camera_indices();
  std::vector<Eigen::Index> members;
  for (std::size_t observation = 0; observation < image_indices.size(); ++observation) {
    if (camera_of_image[image_indices[observation]] == camera) {
      members.push_back(static_cast<Eigen::Index>(observation));
    }
  }
  return members;
}

}  // namespace phase::core::geometry
