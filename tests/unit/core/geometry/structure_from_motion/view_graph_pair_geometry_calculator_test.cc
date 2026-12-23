#include "core/geometry/structure_from_motion/view_graph_pair_geometry_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "core/geometry/structure_from_motion/two_view_test_support.h"

namespace phase::core::geometry {

static domain::sfm::ViewGraph GraphOf(const test_support::TwoViewPoints& points,
                                      Eigen::Index match_count) {
  domain::sfm::ViewGraph graph;
  graph.images().resize(2);
  graph.images()[0].keypoints() = points.first.cast<float>();
  graph.images()[1].keypoints() = points.second.cast<float>();
  domain::sfm::ViewGraphPair pair;
  pair.set_first_image(0);
  pair.set_second_image(1);
  pair.matches().resize(match_count, 2);
  for (Eigen::Index match = 0; match < match_count; ++match) {
    pair.matches().row(match) << static_cast<std::uint32_t>(match),
        static_cast<std::uint32_t>(match);
  }
  graph.pairs().push_back(pair);
  return graph;
}

TEST(ViewGraphPairGeometryCalculatorTest, KeepsTheInlierMatchesAndTheirGeometry) {
  test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(120, false, 61);
  test_support::ReplaceWithOutliers(100, 62, &points);
  const std::vector<domain::sfm::ViewGraphPair> pairs =
      ViewGraphPairGeometryCalculator::Run(GraphOf(points, 120), 0, 1);

  const domain::sfm::ViewGraphPair& pair = pairs[0];
  EXPECT_TRUE(pair.is_valid());
  EXPECT_EQ(pair.configuration(), domain::sfm::TwoViewConfiguration::kUncalibrated);
  EXPECT_GE(pair.matches().rows(), 100);
  EXPECT_LT(pair.matches().rows(), 108);
  EXPECT_EQ(pair.matches()(0, 0), 0u);
  EXPECT_GT(pair.fundamental().norm(), 0.0);
}

TEST(ViewGraphPairGeometryCalculatorTest, MarksAPairWithTooFewMatchesDegenerate) {
  const test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(40, false, 71);
  const std::vector<domain::sfm::ViewGraphPair> pairs =
      ViewGraphPairGeometryCalculator::Run(GraphOf(points, 10), 0, 1);

  const domain::sfm::ViewGraphPair& pair = pairs[0];
  EXPECT_FALSE(pair.is_valid());
  EXPECT_EQ(pair.configuration(), domain::sfm::TwoViewConfiguration::kDegenerate);
  EXPECT_EQ(pair.matches().rows(), 0);
}

TEST(ViewGraphPairGeometryCalculatorTest, VerifiesARangeOfPairsAsItVerifiesAllOfThem) {
  test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(120, false, 61);
  test_support::ReplaceWithOutliers(100, 62, &points);
  domain::sfm::ViewGraph graph = GraphOf(points, 120);
  graph.pairs().push_back(graph.pairs()[0]);
  graph.pairs().push_back(graph.pairs()[0]);
  const std::vector<domain::sfm::ViewGraphPair> all =
      ViewGraphPairGeometryCalculator::Run(graph, 0, 3);
  const std::vector<domain::sfm::ViewGraphPair> last =
      ViewGraphPairGeometryCalculator::Run(graph, 2, 1);

  ASSERT_EQ(all.size(), 3u);
  ASSERT_EQ(last.size(), 1u);
  EXPECT_TRUE(last[0].is_valid());
  ASSERT_EQ(last[0].matches().rows(), all[2].matches().rows());
  EXPECT_TRUE(last[0].matches() == all[2].matches());
  EXPECT_TRUE(last[0].fundamental() == all[2].fundamental());
}

TEST(ViewGraphPairGeometryCalculatorTest, GivesOnlyThePairsTheGraphHas) {
  const test_support::TwoViewPoints points = test_support::MakeTwoViewPoints(40, false, 71);
  const domain::sfm::ViewGraph graph = GraphOf(points, 10);

  EXPECT_EQ(ViewGraphPairGeometryCalculator::Run(graph, 0, 5).size(), 1u);
  EXPECT_TRUE(ViewGraphPairGeometryCalculator::Run(graph, 1, 5).empty());
  EXPECT_TRUE(ViewGraphPairGeometryCalculator::Run(graph, 7, 1).empty());
  EXPECT_TRUE(ViewGraphPairGeometryCalculator::Run(graph, 0, 0).empty());
}

}  // namespace phase::core::geometry
