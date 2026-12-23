#include "domain/sfm/view_graph.h"

#include <gtest/gtest.h>

namespace phase::domain::sfm {

static ViewGraph TwoImageGraph() {
  ViewGraph graph;
  graph.cameras().resize(1);
  graph.set_camera_has_prior_focal_length({0});
  graph.images().resize(2);
  graph.images()[1].set_name("b.jpg");
  ViewGraphPair pair;
  pair.set_first_image(0);
  pair.set_second_image(1);
  pair.matches().setZero(3, 2);
  graph.pairs().push_back(pair);
  return graph;
}

TEST(ViewGraphImageTest, KeepsTheFieldsItIsGiven) {
  ViewGraphImage image;
  image.set_image_id(7);
  image.set_name("a.jpg");
  image.set_camera_index(2);
  image.keypoints().setConstant(4, 2, 1.5f);
  EXPECT_EQ(image.image_id(), 7u);
  EXPECT_EQ(image.name(), "a.jpg");
  EXPECT_EQ(image.camera_index(), 2u);
  EXPECT_EQ(image.keypoints().rows(), 4);
}

TEST(ViewGraphPairTest, StartsValidWithTheIdentityRelativePose) {
  const ViewGraphPair pair;
  EXPECT_TRUE(pair.is_valid());
  EXPECT_EQ(pair.configuration(), TwoViewConfiguration::kUndefined);
  EXPECT_TRUE(pair.rotation_second_from_first().isIdentity());
  EXPECT_TRUE(pair.translation_second_from_first().isZero());
  EXPECT_TRUE(pair.fundamental().isZero());
  EXPECT_EQ(pair.MatchCount(), 0u);
}

TEST(ViewGraphPairTest, KeepsTheFieldsItIsGiven) {
  ViewGraphPair pair;
  pair.set_first_image(1);
  pair.set_second_image(3);
  pair.set_configuration(TwoViewConfiguration::kCalibrated);
  pair.set_essential(Eigen::Matrix3d::Identity());
  pair.set_homography(Eigen::Matrix3d::Constant(2.0));
  pair.set_fundamental(Eigen::Matrix3d::Constant(3.0));
  pair.matches().setZero(5, 2);
  pair.set_translation_second_from_first(Eigen::Vector3d::UnitX());
  pair.set_is_valid(false);
  EXPECT_EQ(pair.first_image(), 1u);
  EXPECT_EQ(pair.second_image(), 3u);
  EXPECT_EQ(pair.configuration(), TwoViewConfiguration::kCalibrated);
  EXPECT_TRUE(pair.essential().isIdentity());
  EXPECT_EQ(pair.homography()(1, 2), 2.0);
  EXPECT_EQ(pair.fundamental()(2, 1), 3.0);
  EXPECT_EQ(pair.MatchCount(), 5u);
  EXPECT_EQ(pair.translation_second_from_first(), Eigen::Vector3d::UnitX());
  EXPECT_FALSE(pair.is_valid());
}

TEST(ViewGraphTest, CountsValidPairs) {
  ViewGraph graph = TwoImageGraph();
  EXPECT_TRUE(graph.IsValid());
  EXPECT_EQ(graph.ValidPairCount(), 1u);
  graph.pairs()[0].set_is_valid(false);
  EXPECT_EQ(graph.ValidPairCount(), 0u);
}

TEST(ViewGraphTest, RejectsIndicesOutsideItsLists) {
  ViewGraph graph = TwoImageGraph();
  graph.images()[0].set_camera_index(1);
  EXPECT_FALSE(graph.IsValid());
  graph = TwoImageGraph();
  graph.pairs()[0].set_second_image(2);
  EXPECT_FALSE(graph.IsValid());
  graph = TwoImageGraph();
  graph.pairs()[0].set_second_image(0);
  EXPECT_FALSE(graph.IsValid());
  graph = TwoImageGraph();
  graph.camera_has_prior_focal_length().clear();
  EXPECT_FALSE(graph.IsValid());
}

}  // namespace phase::domain::sfm
