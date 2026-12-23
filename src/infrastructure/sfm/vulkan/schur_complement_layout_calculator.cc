#include "infrastructure/sfm/vulkan/schur_complement_layout_calculator.h"

namespace phase::infrastructure::sfm {

const SchurComplementTopology& SchurComplementLayout::topology() const {
  return topology_;
}

SchurComplementTopology& SchurComplementLayout::topology() {
  return topology_;
}

void SchurComplementLayout::set_topology(const SchurComplementTopology& topology) {
  topology_ = topology;
}

const std::vector<std::size_t>& SchurComplementLayout::image_of_camera() const {
  return image_of_camera_;
}

std::vector<std::size_t>& SchurComplementLayout::image_of_camera() {
  return image_of_camera_;
}

void SchurComplementLayout::set_image_of_camera(const std::vector<std::size_t>& image_of_camera) {
  image_of_camera_ = image_of_camera;
}

const std::vector<std::size_t>& SchurComplementLayout::track_of_point() const {
  return track_of_point_;
}

std::vector<std::size_t>& SchurComplementLayout::track_of_point() {
  return track_of_point_;
}

void SchurComplementLayout::set_track_of_point(const std::vector<std::size_t>& track_of_point) {
  track_of_point_ = track_of_point;
}

const std::vector<std::uint32_t>& SchurComplementLayout::observation_of_slot() const {
  return observation_of_slot_;
}

std::vector<std::uint32_t>& SchurComplementLayout::observation_of_slot() {
  return observation_of_slot_;
}

void SchurComplementLayout::set_observation_of_slot(
    const std::vector<std::uint32_t>& observation_of_slot) {
  observation_of_slot_ = observation_of_slot;
}

SchurComplementLayout SchurComplementLayoutCalculator::Run(
    const domain::sfm::SfmReconstruction& reconstruction, std::size_t min_track_length) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  SchurComplementLayout layout;
  const std::vector<std::int64_t> camera_of_image =
      AppendRegisteredCameras(reconstruction, &layout);
  layout.topology().set_shared_count(reconstruction.cameras().size());
  layout.topology().point_offsets().push_back(0);
  for (std::size_t track = 0; track < tracks.TrackCount(); ++track) {
    if (CountTrackObservations(tracks, track, camera_of_image) >= min_track_length) {
      AppendTrack(tracks, track, camera_of_image, &layout);
    }
  }
  return layout;
}

std::vector<std::int64_t> SchurComplementLayoutCalculator::AppendRegisteredCameras(
    const domain::sfm::SfmReconstruction& reconstruction, SchurComplementLayout* layout) {
  std::vector<std::int64_t> camera_of_image(reconstruction.ImageCount(), -1);
  for (std::size_t image = 0; image < reconstruction.ImageCount(); ++image) {
    if (reconstruction.is_registered()[image] == 0) {
      continue;
    }
    camera_of_image[image] = static_cast<std::int64_t>(layout->image_of_camera().size());
    layout->image_of_camera().push_back(image);
    layout->topology().camera_shared().push_back(reconstruction.image_camera_indices()[image]);
  }
  return camera_of_image;
}

std::size_t SchurComplementLayoutCalculator::CountTrackObservations(
    const domain::sfm::TrackSet& tracks, std::size_t track,
    const std::vector<std::int64_t>& camera_of_image) {
  std::size_t length = 0;
  for (std::uint32_t observation = tracks.track_offsets()[track];
       observation < tracks.track_offsets()[track + 1]; ++observation) {
    length += camera_of_image[tracks.image_indices()[observation]] >= 0 ? 1 : 0;
  }
  return length;
}

void SchurComplementLayoutCalculator::AppendTrack(const domain::sfm::TrackSet& tracks,
                                                  std::size_t track,
                                                  const std::vector<std::int64_t>& camera_of_image,
                                                  SchurComplementLayout* layout) {
  SchurComplementTopology& topology = layout->topology();
  for (std::uint32_t observation = tracks.track_offsets()[track];
       observation < tracks.track_offsets()[track + 1]; ++observation) {
    const std::int64_t camera = camera_of_image[tracks.image_indices()[observation]];
    if (camera < 0) {
      continue;
    }
    topology.observation_cameras().push_back(static_cast<std::uint32_t>(camera));
    topology.observation_points().push_back(
        static_cast<std::uint32_t>(layout->track_of_point().size()));
    layout->observation_of_slot().push_back(observation);
  }
  layout->track_of_point().push_back(track);
  topology.point_offsets().push_back(
      static_cast<std::uint32_t>(topology.observation_cameras().size()));
}

}  // namespace phase::infrastructure::sfm
