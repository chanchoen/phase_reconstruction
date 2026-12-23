#ifndef CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_TRACK_COLOR_CALCULATOR_H_
#define CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_TRACK_COLOR_CALCULATOR_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <stop_token>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/module/reconstruction/pose_solve/sfm_image_reader.h"
#include "domain/frame/rgb_image.h"
#include "domain/sfm/sfm_reconstruction.h"

namespace phase::core::module {

class TrackColorCalculator {
 public:
  static Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> Run(
      const domain::sfm::SfmReconstruction& reconstruction, const SfmImages& images,
      std::stop_token stop_token);

 private:
  struct ColorSample {
    std::uint32_t track = 0;
    std::array<std::uint8_t, domain::frame::RgbImage::kChannelCount_> color = {};
  };

  static std::vector<std::vector<std::uint32_t>> CalculateImageObservations(
      const domain::sfm::SfmReconstruction& reconstruction);
  static std::vector<std::uint32_t> CalculateObservationTracks(const domain::sfm::TrackSet& tracks);
  static std::vector<std::vector<ColorSample>> SampleImages(
      const domain::sfm::SfmReconstruction& reconstruction, const SfmImages& images,
      const std::vector<std::vector<std::uint32_t>>& observations,
      const std::vector<std::uint32_t>& observation_tracks, std::stop_token stop_token);
  static std::vector<ColorSample> SampleImage(const domain::frame::RgbImage& image,
                                              const domain::sfm::TrackSet& tracks,
                                              const std::vector<std::uint32_t>& observations,
                                              const std::vector<std::uint32_t>& observation_tracks);
  static Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> CalculateMeanColors(
      const std::vector<std::vector<ColorSample>>& samples, Eigen::Index track_count);

  static constexpr std::uint8_t kUnknownColor_ = 128;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_TRACK_COLOR_CALCULATOR_H_
