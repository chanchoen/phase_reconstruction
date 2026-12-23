#include "domain/splat/gaussian_set.h"

#include <gtest/gtest.h>

namespace phase::domain::splat {

static GaussianSet MakeSet(Eigen::Index count) {
  GaussianSet gaussians;
  gaussians.set_sh_degree(0);
  gaussians.positions() = Eigen::MatrixXf::Zero(count, 3);
  gaussians.log_scales() = Eigen::MatrixXf::Zero(count, 3);
  gaussians.rotations() = Eigen::MatrixXf::Zero(count, 4);
  gaussians.logit_opacities() = Eigen::VectorXf::Zero(count);
  gaussians.sh_coefficients() = Eigen::MatrixXf::Zero(count, GaussianSet::ShColumnCount(0));
  return gaussians;
}

TEST(GaussianSetTest, StartsEmptyAtTheHighestShDegree) {
  const GaussianSet gaussians;
  EXPECT_EQ(gaussians.size(), 0);
  EXPECT_TRUE(gaussians.empty());
  EXPECT_EQ(gaussians.sh_degree(), GaussianSet::kMaxShDegree_);
}

TEST(GaussianSetTest, ShColumnCountHoldsThreeColorsPerBand) {
  EXPECT_EQ(GaussianSet::ShColumnCount(0), 3);
  EXPECT_EQ(GaussianSet::ShColumnCount(1), 12);
  EXPECT_EQ(GaussianSet::ShColumnCount(3), 48);
}

TEST(GaussianSetTest, ASetIsValidWhenEveryFieldHasARowPerGaussian) {
  GaussianSet gaussians = MakeSet(5);
  EXPECT_TRUE(gaussians.IsValid());
  EXPECT_EQ(gaussians.size(), 5);
  gaussians.logit_opacities() = Eigen::VectorXf::Zero(4);
  EXPECT_FALSE(gaussians.IsValid());
}

}  // namespace phase::domain::splat
