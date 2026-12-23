#include "core/geometry/structure_from_motion/view_graph_pair_geometry_calculator.h"

#include <algorithm>
#include <cstdint>

#include "core/geometry/structure_from_motion/two_view_geometry_calculator_with_ransac.h"
#include "core/geometry/structure_from_motion/view_graph_pair_inlier_calculator.h"
#include "wrapped_external/tbb_include.h"

namespace phase::core::geometry {

std::vector<domain::sfm::ViewGraphPair> ViewGraphPairGeometryCalculator::Run(
    const domain::sfm::ViewGraph& graph, std::size_t first_pair, std::size_t pair_count) {
  const std::size_t begin = std::min(first_pair, graph.pairs().size());
  std::vector<domain::sfm::ViewGraphPair> verified(
      std::min(pair_count, graph.pairs().size() - begin));
  tbb::parallel_for(tbb::blocked_range<std::size_t>(0, verified.size(), kPairsPerTask_),
                    [&graph, &verified, begin](const tbb::blocked_range<std::size_t>& range) {
                      for (std::size_t pair = range.begin(); pair < range.end(); ++pair) {
                        verified[pair] = VerifyPair(graph, begin + pair);
                      }
                    });
  return verified;
}

domain::sfm::ViewGraphPair ViewGraphPairGeometryCalculator::VerifyPair(
    const domain::sfm::ViewGraph& graph, std::size_t pair_index) {
  const domain::sfm::ViewGraphPair& pair = graph.pairs()[pair_index];
  const Eigen::Matrix<Eigen::Index, Eigen::Dynamic, 1> first_rows =
      pair.matches().col(0).cast<Eigen::Index>();
  const Eigen::Matrix<Eigen::Index, Eigen::Dynamic, 1> second_rows =
      pair.matches().col(1).cast<Eigen::Index>();
  const TwoViewGeometryCalculatorWithRansac::Points first_points =
      graph.images()[pair.first_image()].keypoints()(first_rows, Eigen::all).cast<double>();
  const TwoViewGeometryCalculatorWithRansac::Points second_points =
      graph.images()[pair.second_image()].keypoints()(second_rows, Eigen::all).cast<double>();
  const TwoViewGeometry geometry = TwoViewGeometryCalculatorWithRansac::Run(
      first_points, second_points, static_cast<std::uint32_t>(pair_index));
  domain::sfm::ViewGraphPair verified =
      ViewGraphPairInlierCalculator::Run(pair, geometry.is_inlier());
  verified.set_configuration(geometry.configuration());
  verified.set_fundamental(geometry.fundamental());
  verified.set_homography(geometry.homography());
  verified.set_is_valid(geometry.configuration() != domain::sfm::TwoViewConfiguration::kDegenerate);
  return verified;
}

}  // namespace phase::core::geometry
