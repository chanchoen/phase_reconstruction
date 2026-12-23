#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_OBSERVATION_FILTER_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_OBSERVATION_FILTER_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "domain/sfm/sfm_reconstruction.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class ObservationFilterOptions {
 public:
  double max_angle_degrees() const;
  void set_max_angle_degrees(double max_angle_degrees);
  double max_normalized_error() const;
  void set_max_normalized_error(double max_normalized_error);
  double min_triangulation_angle_degrees() const;
  void set_min_triangulation_angle_degrees(double min_triangulation_angle_degrees);
  std::size_t min_track_length() const;
  void set_min_track_length(std::size_t min_track_length);
  std::size_t min_image_observation_count() const;
  void set_min_image_observation_count(std::size_t min_image_observation_count);

 private:
  double max_angle_degrees_ = 0.0;
  double max_normalized_error_ = 0.0;
  double min_triangulation_angle_degrees_ = 0.0;
  std::size_t min_track_length_ = 2;
  std::size_t min_image_observation_count_ = 0;
};

class ObservationFilterCalculator {
 public:
  static std::optional<domain::sfm::SfmReconstruction> Run(
      const domain::sfm::SfmReconstruction& reconstruction,
      const ObservationFilterOptions& options);

 private:
  using Rays = Eigen::Matrix<double, Eigen::Dynamic, 2>;

  static std::vector<std::uint8_t> SelectObservations(
      const domain::sfm::SfmReconstruction& reconstruction, const Rays& rays,
      const ObservationFilterOptions& options);
  static bool IsWithinLimits(const Eigen::Vector3d& in_camera, const Eigen::RowVector2d& ray,
                             const ObservationFilterOptions& options);
  static bool IsWide(const std::vector<Eigen::Vector3d>& directions, double max_cosine);
  static void RejectNarrowTracks(const domain::sfm::SfmReconstruction& reconstruction,
                                 const Rays& rays, double min_angle_degrees,
                                 std::vector<std::uint8_t>* is_kept);
  static void RejectSparseImages(const domain::sfm::SfmReconstruction& reconstruction,
                                 std::size_t min_image_observation_count,
                                 std::vector<std::uint8_t>* is_kept);
  static domain::sfm::SfmReconstruction KeepObservations(
      const domain::sfm::SfmReconstruction& reconstruction,
      const std::vector<std::uint8_t>& is_kept, std::size_t min_track_length);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_OBSERVATION_FILTER_CALCULATOR_H_
