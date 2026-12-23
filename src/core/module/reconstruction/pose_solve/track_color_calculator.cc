#include "core/module/reconstruction/pose_solve/track_color_calculator.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "core/io/path/text_path_converter.h"
#include "wrapped_external/tbb_include.h"

namespace phase::core::module {

Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> TrackColorCalculator::Run(
    const domain::sfm::SfmReconstruction& reconstruction, const SfmImages& images,
    std::stop_token stop_token) {
  const std::vector<std::vector<std::uint32_t>> observations =
      CalculateImageObservations(reconstruction);
  const std::vector<std::vector<ColorSample>> samples =
      SampleImages(reconstruction, images, observations,
                   CalculateObservationTracks(reconstruction.tracks()), stop_token);
  return CalculateMeanColors(samples,
                             static_cast<Eigen::Index>(reconstruction.tracks().TrackCount()));
}

std::vector<std::vector<std::uint32_t>> TrackColorCalculator::CalculateImageObservations(
    const domain::sfm::SfmReconstruction& reconstruction) {
  const std::vector<std::uint32_t>& image_indices = reconstruction.tracks().image_indices();
  std::vector<std::vector<std::uint32_t>> observations(reconstruction.ImageCount());
  for (std::size_t observation = 0; observation < image_indices.size(); ++observation) {
    const std::uint32_t image = image_indices[observation];
    if (reconstruction.is_registered()[image] != 0) {
      observations[image].push_back(static_cast<std::uint32_t>(observation));
    }
  }
  return observations;
}

std::vector<std::uint32_t> TrackColorCalculator::CalculateObservationTracks(
    const domain::sfm::TrackSet& tracks) {
  std::vector<std::uint32_t> observation_tracks(tracks.ObservationCount(), 0);
  for (std::size_t track = 0; track < tracks.TrackCount(); ++track) {
    for (std::uint32_t observation = tracks.track_offsets()[track];
         observation < tracks.track_offsets()[track + 1]; ++observation) {
      observation_tracks[observation] = static_cast<std::uint32_t>(track);
    }
  }
  return observation_tracks;
}

std::vector<std::vector<TrackColorCalculator::ColorSample>> TrackColorCalculator::SampleImages(
    const domain::sfm::SfmReconstruction& reconstruction, const SfmImages& images,
    const std::vector<std::vector<std::uint32_t>>& observations,
    const std::vector<std::uint32_t>& observation_tracks, std::stop_token stop_token) {
  const domain::sfm::TrackSet& tracks = reconstruction.tracks();
  std::vector<std::vector<ColorSample>> samples(reconstruction.ImageCount());
  tbb::parallel_for(std::size_t{0}, reconstruction.ImageCount(),
                    [&reconstruction, &images, &observations, &observation_tracks, &tracks,
                     &samples, stop_token](std::size_t image_index) {
                      if (observations[image_index].empty() || stop_token.stop_requested()) {
                        return;
                      }
                      const std::shared_ptr<const domain::frame::RgbImage> image =
                          SfmImageReader::Run(images, reconstruction.image_names()[image_index]);
                      if (image == nullptr) {
                        return;
                      }
                      samples[image_index] = SampleImage(*image, tracks, observations[image_index],
                                                         observation_tracks);
                    });
  return samples;
}

std::vector<TrackColorCalculator::ColorSample> TrackColorCalculator::SampleImage(
    const domain::frame::RgbImage& image, const domain::sfm::TrackSet& tracks,
    const std::vector<std::uint32_t>& observations,
    const std::vector<std::uint32_t>& observation_tracks) {
  std::vector<ColorSample> samples;
  if (image.width() <= 0 || image.height() <= 0 ||
      image.pixels().size() < static_cast<std::size_t>(image.width()) *
                                  static_cast<std::size_t>(image.height()) *
                                  domain::frame::RgbImage::kChannelCount_) {
    return samples;
  }
  samples.reserve(observations.size());
  for (const std::uint32_t observation : observations) {
    const int column =
        std::clamp(static_cast<int>(tracks.positions()(observation, 0)), 0, image.width() - 1);
    const int row =
        std::clamp(static_cast<int>(tracks.positions()(observation, 1)), 0, image.height() - 1);
    const std::size_t offset =
        (static_cast<std::size_t>(row) * static_cast<std::size_t>(image.width()) +
         static_cast<std::size_t>(column)) *
        domain::frame::RgbImage::kChannelCount_;
    ColorSample sample;
    sample.track = observation_tracks[observation];
    for (std::size_t channel = 0; channel < domain::frame::RgbImage::kChannelCount_; ++channel) {
      sample.color[channel] = image.pixels()[offset + channel];
    }
    samples.push_back(sample);
  }
  return samples;
}

Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> TrackColorCalculator::CalculateMeanColors(
    const std::vector<std::vector<ColorSample>>& samples, Eigen::Index track_count) {
  Eigen::Matrix<double, Eigen::Dynamic, 3> sums =
      Eigen::Matrix<double, Eigen::Dynamic, 3>::Zero(track_count, 3);
  Eigen::VectorXd counts = Eigen::VectorXd::Zero(track_count);
  for (const auto& image_samples : samples) {
    for (const auto& sample : image_samples) {
      for (std::size_t channel = 0; channel < domain::frame::RgbImage::kChannelCount_; ++channel) {
        sums(sample.track, static_cast<Eigen::Index>(channel)) +=
            static_cast<double>(sample.color[channel]);
      }
      counts(sample.track) += 1.0;
    }
  }
  Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> colors =
      Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>::Constant(track_count, 3, kUnknownColor_);
  for (Eigen::Index track = 0; track < track_count; ++track) {
    if (counts(track) > 0.0) {
      for (Eigen::Index channel = 0; channel < sums.cols(); ++channel) {
        colors(track, channel) =
            static_cast<std::uint8_t>(std::lround(sums(track, channel) / counts(track)));
      }
    }
  }
  return colors;
}

}  // namespace phase::core::module
