#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_LARGEST_VIEW_GRAPH_COMPONENT_CALCULATOR_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_LARGEST_VIEW_GRAPH_COMPONENT_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/geometry/clustering/disjoint_set_calculator.h"
#include "domain/sfm/view_graph.h"

namespace phase::core::geometry {

class LargestViewGraphComponentCalculator {
 public:
  static std::vector<std::uint8_t> Run(const domain::sfm::ViewGraph& graph,
                                       const std::vector<std::uint8_t>& is_valid_pair);

 private:
  static DisjointSetCalculator::Pairs CollectValidPairs(
      const domain::sfm::ViewGraph& graph, const std::vector<std::uint8_t>& is_valid_pair);
  static std::vector<std::uint8_t> CalculatePairedImages(const DisjointSetCalculator::Pairs& pairs,
                                                         std::size_t image_count);
  static std::uint32_t FindLargestRoot(const std::vector<std::uint32_t>& roots,
                                       const std::vector<std::uint8_t>& has_pair);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_LARGEST_VIEW_GRAPH_COMPONENT_CALCULATOR_H_
