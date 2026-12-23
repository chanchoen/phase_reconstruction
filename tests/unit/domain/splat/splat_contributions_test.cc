#include "domain/splat/splat_contributions.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <map>
#include <vector>

namespace phase::domain::splat {

TEST(SplatContributionsTest, StartsEmpty) {
  const SplatContributions contributions;
  EXPECT_TRUE(contributions.label_weights().empty());
  EXPECT_EQ(contributions.total_weight().size(), 0);
  EXPECT_EQ(contributions.expected_depth().size(), 0);
  EXPECT_EQ(contributions.alpha().size(), 0);
}

TEST(SplatContributionsTest, KeepsTheFieldsItIsGiven) {
  std::vector<std::map<std::uint32_t, float>> label_weights(2);
  label_weights[0][1u] = 0.5f;
  const Eigen::VectorXf total_weight = Eigen::VectorXf::Constant(2, 0.5f);
  const Eigen::MatrixXf expected_depth = Eigen::MatrixXf::Constant(2, 1, 3.0f);
  const Eigen::MatrixXf alpha = Eigen::MatrixXf::Constant(2, 1, 0.25f);
  SplatContributions contributions;
  contributions.set_label_weights(label_weights);
  contributions.set_total_weight(total_weight);
  contributions.set_expected_depth(expected_depth);
  contributions.set_alpha(alpha);
  EXPECT_EQ(contributions.label_weights(), label_weights);
  EXPECT_EQ(contributions.total_weight(), total_weight);
  EXPECT_EQ(contributions.expected_depth(), expected_depth);
  EXPECT_EQ(contributions.alpha(), alpha);
}

TEST(SplatContributionsTest, EditsTheWeightsAndImagesInPlace) {
  SplatContributions contributions;
  contributions.label_weights().resize(1);
  contributions.label_weights()[0][7u] = 0.75f;
  contributions.total_weight() = Eigen::VectorXf::Zero(1);
  contributions.expected_depth() = Eigen::MatrixXf::Zero(1, 1);
  contributions.alpha() = Eigen::MatrixXf::Ones(1, 1);
  EXPECT_FLOAT_EQ(contributions.label_weights()[0].at(7u), 0.75f);
  EXPECT_EQ(contributions.total_weight().size(), 1);
  EXPECT_EQ(contributions.expected_depth().size(), 1);
  EXPECT_FLOAT_EQ(contributions.alpha()(0, 0), 1.0f);
}

}  // namespace phase::domain::splat
