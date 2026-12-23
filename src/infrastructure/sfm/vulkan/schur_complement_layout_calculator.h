#ifndef INFRASTRUCTURE_SFM_VULKAN_SCHUR_COMPLEMENT_LAYOUT_CALCULATOR_H_
#define INFRASTRUCTURE_SFM_VULKAN_SCHUR_COMPLEMENT_LAYOUT_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "domain/sfm/sfm_reconstruction.h"
#include "infrastructure/sfm/vulkan/schur_complement_pass_with_vulkan.h"

namespace phase::infrastructure::sfm {

class SchurComplementLayout {
 public:
  const SchurComplementTopology& topology() const;
  SchurComplementTopology& topology();
  void set_topology(const SchurComplementTopology& topology);
  const std::vector<std::size_t>& image_of_camera() const;
  std::vector<std::size_t>& image_of_camera();
  void set_image_of_camera(const std::vector<std::size_t>& image_of_camera);
  const std::vector<std::size_t>& track_of_point() const;
  std::vector<std::size_t>& track_of_point();
  void set_track_of_point(const std::vector<std::size_t>& track_of_point);
  const std::vector<std::uint32_t>& observation_of_slot() const;
  std::vector<std::uint32_t>& observation_of_slot();
  void set_observation_of_slot(const std::vector<std::uint32_t>& observation_of_slot);

 private:
  SchurComplementTopology topology_;
  std::vector<std::size_t> image_of_camera_;
  std::vector<std::size_t> track_of_point_;
  std::vector<std::uint32_t> observation_of_slot_;
};

class SchurComplementLayoutCalculator {
 public:
  static SchurComplementLayout Run(const domain::sfm::SfmReconstruction& reconstruction,
                                   std::size_t min_track_length);

 private:
  static std::vector<std::int64_t> AppendRegisteredCameras(
      const domain::sfm::SfmReconstruction& reconstruction, SchurComplementLayout* layout);
  static std::size_t CountTrackObservations(const domain::sfm::TrackSet& tracks, std::size_t track,
                                            const std::vector<std::int64_t>& camera_of_image);
  static void AppendTrack(const domain::sfm::TrackSet& tracks, std::size_t track,
                          const std::vector<std::int64_t>& camera_of_image,
                          SchurComplementLayout* layout);
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_SCHUR_COMPLEMENT_LAYOUT_CALCULATOR_H_
