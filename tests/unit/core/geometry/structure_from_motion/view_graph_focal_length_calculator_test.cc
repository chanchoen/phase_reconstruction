#include "core/geometry/structure_from_motion/view_graph_focal_length_calculator.h"

#include <gtest/gtest.h>

#include <vector>

#include "test_support/synthetic_sfm_scene.h"

namespace phase::core::geometry {

TEST(ViewGraphFocalLengthCalculatorTest, FindsTheFocalLengthFromFundamentalMatrices) {
  test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  scene.graph.cameras()[0].params()[0] = 900.0;
  scene.graph.set_camera_has_prior_focal_length({0});

  const std::vector<domain::frame::SparseCamera> cameras =
      ViewGraphFocalLengthCalculator::Run(scene.graph);

  ASSERT_EQ(cameras.size(), 1u);
  EXPECT_NEAR(cameras[0].params()[0], 500.0, 0.5);
  EXPECT_EQ(cameras[0].params()[1], 320.0);
}

TEST(ViewGraphFocalLengthCalculatorTest, KeepsACameraWithAPriorFocalLength) {
  test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  scene.graph.cameras()[0].params()[0] = 900.0;

  EXPECT_EQ(ViewGraphFocalLengthCalculator::Run(scene.graph)[0].params()[0], 900.0);
}

TEST(ViewGraphFocalLengthCalculatorTest, KeepsTheFocalLengthWithoutFundamentalMatrices) {
  test_support::SyntheticSfmScene scene = test_support::MakeSyntheticSfmScene({});
  scene.graph.cameras()[0].params()[0] = 900.0;
  scene.graph.set_camera_has_prior_focal_length({0});
  for (auto& pair : scene.graph.pairs()) {
    pair.set_configuration(domain::sfm::TwoViewConfiguration::kPlanarOrPanoramic);
  }

  EXPECT_EQ(ViewGraphFocalLengthCalculator::Run(scene.graph)[0].params()[0], 900.0);
}

}  // namespace phase::core::geometry
