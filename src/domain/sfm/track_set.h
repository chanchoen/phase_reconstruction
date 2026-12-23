#ifndef DOMAIN_SFM_TRACK_SET_H_
#define DOMAIN_SFM_TRACK_SET_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::sfm {

class TrackSet {
 public:
  bool IsValid() const;
  std::size_t TrackCount() const;
  std::size_t ObservationCount() const;

  const std::vector<std::uint32_t>& image_indices() const;
  std::vector<std::uint32_t>& image_indices();
  void set_image_indices(const std::vector<std::uint32_t>& image_indices);
  const std::vector<std::uint32_t>& feature_indices() const;
  std::vector<std::uint32_t>& feature_indices();
  void set_feature_indices(const std::vector<std::uint32_t>& feature_indices);
  const Eigen::Matrix<float, Eigen::Dynamic, 2>& positions() const;
  Eigen::Matrix<float, Eigen::Dynamic, 2>& positions();
  void set_positions(const Eigen::Matrix<float, Eigen::Dynamic, 2>& positions);
  const std::vector<std::uint32_t>& track_offsets() const;
  std::vector<std::uint32_t>& track_offsets();
  void set_track_offsets(const std::vector<std::uint32_t>& track_offsets);

 private:
  std::vector<std::uint32_t> image_indices_;
  std::vector<std::uint32_t> feature_indices_;
  Eigen::Matrix<float, Eigen::Dynamic, 2> positions_;
  std::vector<std::uint32_t> track_offsets_;
};

}  // namespace phase::domain::sfm

#endif  // DOMAIN_SFM_TRACK_SET_H_
