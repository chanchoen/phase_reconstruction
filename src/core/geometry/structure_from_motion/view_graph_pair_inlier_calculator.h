#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_PAIR_INLIER_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_PAIR_INLIER_CALCULATOR_H_

#include <cstdint>
#include <vector>

#include "domain/sfm/view_graph.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class ViewGraphPairInlierCalculator {
 public:
  static domain::sfm::ViewGraphPair Run(const domain::sfm::ViewGraphPair& pair,
                                        const std::vector<std::uint8_t>& is_inlier);

 private:
  static Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2> SelectInlierMatches(
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>& matches,
      const std::vector<std::uint8_t>& is_inlier);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_PAIR_INLIER_CALCULATOR_H_
