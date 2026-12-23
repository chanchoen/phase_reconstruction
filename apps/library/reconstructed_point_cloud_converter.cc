#include "apps/library/reconstructed_point_cloud_converter.h"

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace phase::apps::library {

std::shared_ptr<const ReconstructedPointCloud> ReconstructedPointCloudConverter::Run(
    const domain::geometry::PointCloud& point_cloud) {
  std::vector<float> positions;
  std::vector<std::uint8_t> colors;
  positions.reserve(static_cast<std::size_t>(point_cloud.positions().size()));
  colors.reserve(static_cast<std::size_t>(point_cloud.colors().size()));
  for (Eigen::Index row = 0; row < point_cloud.size(); ++row) {
    for (Eigen::Index column = 0; column < 3; ++column) {
      positions.push_back(point_cloud.positions()(row, column));
      colors.push_back(point_cloud.colors()(row, column));
    }
  }
  return std::make_shared<ReconstructedPointCloud>(std::move(positions), std::move(colors));
}

}  // namespace phase::apps::library
