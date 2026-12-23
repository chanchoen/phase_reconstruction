#include "core/geometry/structure_from_motion/largest_view_graph_component_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <utility>
#include <vector>

namespace phase::core::geometry {

static domain::sfm::ViewGraph Graph(std::size_t image_count,
                                    const std::vector<std::pair<std::size_t, std::size_t>>& pairs) {
  domain::sfm::ViewGraph graph;
  graph.images().resize(image_count);
  for (const auto& [first, second] : pairs) {
    domain::sfm::ViewGraphPair pair;
    pair.set_first_image(first);
    pair.set_second_image(second);
    graph.pairs().push_back(pair);
  }
  return graph;
}

TEST(LargestViewGraphComponentCalculatorTest, MarksTheImagesOfTheLargestComponent) {
  const domain::sfm::ViewGraph graph = Graph(7, {{0, 1}, {2, 3}, {3, 4}, {4, 6}});
  EXPECT_EQ(LargestViewGraphComponentCalculator::Run(graph, std::vector<std::uint8_t>(4, 1)),
            (std::vector<std::uint8_t>{0, 0, 1, 1, 1, 0, 1}));
}

TEST(LargestViewGraphComponentCalculatorTest, IgnoresInvalidPairs) {
  const domain::sfm::ViewGraph graph = Graph(5, {{0, 1}, {1, 2}, {2, 3}, {3, 4}});
  const std::vector<std::uint8_t> is_valid_pair{1, 0, 1, 1};
  EXPECT_EQ(LargestViewGraphComponentCalculator::Run(graph, is_valid_pair),
            (std::vector<std::uint8_t>{0, 0, 1, 1, 1}));
}

TEST(LargestViewGraphComponentCalculatorTest, MarksNothingWithoutPairs) {
  EXPECT_EQ(LargestViewGraphComponentCalculator::Run(Graph(3, {}), std::vector<std::uint8_t>()),
            (std::vector<std::uint8_t>{0, 0, 0}));
}

}  // namespace phase::core::geometry
