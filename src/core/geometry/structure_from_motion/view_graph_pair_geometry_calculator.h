#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_PAIR_GEOMETRY_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_PAIR_GEOMETRY_CALCULATOR_H_

#include <cstddef>
#include <vector>

#include "domain/sfm/view_graph.h"

namespace phase::core::geometry {

class ViewGraphPairGeometryCalculator {
 public:
  static std::vector<domain::sfm::ViewGraphPair> Run(const domain::sfm::ViewGraph& graph,
                                                     std::size_t first_pair,
                                                     std::size_t pair_count);

 private:
  static domain::sfm::ViewGraphPair VerifyPair(const domain::sfm::ViewGraph& graph,
                                               std::size_t pair_index);

  static constexpr std::size_t kPairsPerTask_ = 4;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_VIEW_GRAPH_PAIR_GEOMETRY_CALCULATOR_H_
