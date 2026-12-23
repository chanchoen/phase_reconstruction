#include "core/geometry/structure_from_motion/largest_view_graph_component_calculator.h"

namespace phase::core::geometry {

std::vector<std::uint8_t> LargestViewGraphComponentCalculator::Run(
    const domain::sfm::ViewGraph& graph, const std::vector<std::uint8_t>& is_valid_pair) {
  const std::size_t image_count = graph.images().size();
  const DisjointSetCalculator::Pairs pairs = CollectValidPairs(graph, is_valid_pair);
  const DisjointSets components = DisjointSetCalculator::Run(image_count, pairs);
  const std::vector<std::uint8_t> has_pair = CalculatePairedImages(pairs, image_count);
  const std::uint32_t largest_root = FindLargestRoot(components.roots(), has_pair);
  std::vector<std::uint8_t> is_member(image_count, 0);
  for (std::size_t image = 0; image < image_count; ++image) {
    is_member[image] = has_pair[image] != 0 && components.roots()[image] == largest_root ? 1 : 0;
  }
  return is_member;
}

DisjointSetCalculator::Pairs LargestViewGraphComponentCalculator::CollectValidPairs(
    const domain::sfm::ViewGraph& graph, const std::vector<std::uint8_t>& is_valid_pair) {
  const std::vector<domain::sfm::ViewGraphPair>& graph_pairs = graph.pairs();
  DisjointSetCalculator::Pairs pairs(static_cast<Eigen::Index>(graph_pairs.size()), 2);
  Eigen::Index valid_count = 0;
  for (std::size_t pair = 0; pair < graph_pairs.size(); ++pair) {
    if (is_valid_pair[pair] == 0) {
      continue;
    }
    pairs(valid_count, 0) = static_cast<std::uint32_t>(graph_pairs[pair].first_image());
    pairs(valid_count, 1) = static_cast<std::uint32_t>(graph_pairs[pair].second_image());
    ++valid_count;
  }
  pairs.conservativeResize(valid_count, 2);
  return pairs;
}

std::vector<std::uint8_t> LargestViewGraphComponentCalculator::CalculatePairedImages(
    const DisjointSetCalculator::Pairs& pairs, std::size_t image_count) {
  std::vector<std::uint8_t> has_pair(image_count, 0);
  for (Eigen::Index pair = 0; pair < pairs.rows(); ++pair) {
    has_pair[pairs(pair, 0)] = 1;
    has_pair[pairs(pair, 1)] = 1;
  }
  return has_pair;
}

std::uint32_t LargestViewGraphComponentCalculator::FindLargestRoot(
    const std::vector<std::uint32_t>& roots, const std::vector<std::uint8_t>& has_pair) {
  std::vector<std::size_t> sizes(roots.size(), 0);
  std::uint32_t largest_root = 0;
  std::size_t largest_size = 0;
  for (std::size_t image = 0; image < roots.size(); ++image) {
    if (has_pair[image] == 0) {
      continue;
    }
    const std::uint32_t root = roots[image];
    ++sizes[root];
    if (sizes[root] > largest_size) {
      largest_size = sizes[root];
      largest_root = root;
    }
  }
  return largest_root;
}

}  // namespace phase::core::geometry
