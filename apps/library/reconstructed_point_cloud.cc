#include "phase/reconstructed_point_cloud.h"

#include <stdexcept>
#include <utility>

namespace phase {

ReconstructedPointCloud::ReconstructedPointCloud(std::vector<float> positions,
                                                 std::vector<std::uint8_t> colors)
    : positions_(std::move(positions)), colors_(std::move(colors)) {
  if (positions_.size() % 3 != 0 || positions_.size() != colors_.size()) {
    throw std::invalid_argument("Each point needs three coordinates and three color values.");
  }
}

const std::vector<float>& ReconstructedPointCloud::positions() const {
  return positions_;
}

const std::vector<std::uint8_t>& ReconstructedPointCloud::colors() const {
  return colors_;
}

}  // namespace phase
