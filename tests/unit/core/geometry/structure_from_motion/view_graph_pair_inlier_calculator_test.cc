#include "core/geometry/structure_from_motion/view_graph_pair_inlier_calculator.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace phase::core::geometry {

TEST(ViewGraphPairInlierCalculatorTest, KeepsTheInlierMatchesInTheirOrder) {
  domain::sfm::ViewGraphPair pair;
  pair.matches().resize(4, 2);
  pair.matches() << 0, 10, 1, 11, 2, 12, 3, 13;

  const domain::sfm::ViewGraphPair inliers =
      ViewGraphPairInlierCalculator::Run(pair, std::vector<std::uint8_t>{0, 1, 0, 1});

  ASSERT_EQ(inliers.MatchCount(), 2u);
  EXPECT_EQ(inliers.matches()(0, 0), 1u);
  EXPECT_EQ(inliers.matches()(1, 1), 13u);
}

TEST(ViewGraphPairInlierCalculatorTest, KeepsTheOtherFieldsOfThePair) {
  domain::sfm::ViewGraphPair pair;
  pair.set_first_image(2);
  pair.set_second_image(5);
  pair.set_configuration(domain::sfm::TwoViewConfiguration::kPlanar);
  pair.set_translation_second_from_first(Eigen::Vector3d::UnitZ());
  pair.set_is_valid(false);
  pair.matches().resize(1, 2);
  pair.matches() << 4, 7;

  const domain::sfm::ViewGraphPair inliers =
      ViewGraphPairInlierCalculator::Run(pair, std::vector<std::uint8_t>{1});

  EXPECT_EQ(inliers.first_image(), 2u);
  EXPECT_EQ(inliers.second_image(), 5u);
  EXPECT_EQ(inliers.configuration(), domain::sfm::TwoViewConfiguration::kPlanar);
  EXPECT_EQ(inliers.translation_second_from_first(), Eigen::Vector3d::UnitZ());
  EXPECT_FALSE(inliers.is_valid());
  EXPECT_EQ(inliers.MatchCount(), 1u);
}

}  // namespace phase::core::geometry
