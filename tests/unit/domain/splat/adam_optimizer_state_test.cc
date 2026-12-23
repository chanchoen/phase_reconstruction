#include "domain/splat/adam_optimizer_state.h"

#include <gtest/gtest.h>

namespace phase::domain::splat {

static GaussianParameterMoments MomentsOf(Eigen::Index count, float first_value) {
  GaussianParameterMoments moments;
  moments.positions() = Eigen::MatrixXf::Zero(count, 3);
  moments.log_scales() = Eigen::MatrixXf::Zero(count, 3);
  moments.rotations() = Eigen::MatrixXf::Zero(count, 4);
  moments.logit_opacities() = Eigen::VectorXf::Zero(count);
  moments.sh_coefficients() = Eigen::MatrixXf::Zero(count, 3);
  for (Eigen::Index row = 0; row < count; ++row) {
    const float value = first_value + static_cast<float>(row);
    moments.positions().row(row).setConstant(value);
    moments.log_scales().row(row).setConstant(value);
    moments.rotations().row(row).setConstant(value);
    moments.logit_opacities()(row) = value;
    moments.sh_coefficients().row(row).setConstant(value);
  }
  return moments;
}

static AdamOptimizerState StartedState(Eigen::Index count) {
  AdamOptimizerState state;
  state.set_first_moments(MomentsOf(count, 1.0f));
  state.set_second_moments(MomentsOf(count, 10.0f));
  state.set_step_count(5);
  return state;
}

static bool RowIs(const GaussianParameterMoments& moments, Eigen::Index row, float value) {
  return (moments.positions().row(row).array() == value).all() &&
         (moments.log_scales().row(row).array() == value).all() &&
         (moments.rotations().row(row).array() == value).all() &&
         moments.logit_opacities()(row) == value &&
         (moments.sh_coefficients().row(row).array() == value).all();
}

TEST(GaussianParameterMomentsTest, StartsEmptyAndValid) {
  const GaussianParameterMoments moments;
  EXPECT_EQ(moments.positions().size(), 0);
  EXPECT_EQ(moments.log_scales().size(), 0);
  EXPECT_EQ(moments.rotations().size(), 0);
  EXPECT_EQ(moments.logit_opacities().size(), 0);
  EXPECT_EQ(moments.sh_coefficients().size(), 0);
  EXPECT_TRUE(moments.IsValid());
}

TEST(GaussianParameterMomentsTest, KeepsTheFieldsItIsGiven) {
  const Eigen::MatrixXf positions = Eigen::MatrixXf::Constant(2, 3, 1.0f);
  const Eigen::MatrixXf log_scales = Eigen::MatrixXf::Constant(2, 3, 2.0f);
  const Eigen::MatrixXf rotations = Eigen::MatrixXf::Constant(2, 4, 3.0f);
  const Eigen::VectorXf logit_opacities = Eigen::VectorXf::Constant(2, 4.0f);
  const Eigen::MatrixXf sh_coefficients = Eigen::MatrixXf::Constant(2, 3, 5.0f);
  GaussianParameterMoments moments;
  moments.set_positions(positions);
  moments.set_log_scales(log_scales);
  moments.set_rotations(rotations);
  moments.set_logit_opacities(logit_opacities);
  moments.set_sh_coefficients(sh_coefficients);
  EXPECT_EQ(moments.positions(), positions);
  EXPECT_EQ(moments.log_scales(), log_scales);
  EXPECT_EQ(moments.rotations(), rotations);
  EXPECT_EQ(moments.logit_opacities(), logit_opacities);
  EXPECT_EQ(moments.sh_coefficients(), sh_coefficients);
  EXPECT_TRUE(moments.IsValid());
}

TEST(AdamOptimizerStateTest, StartsAtStepZero) {
  const AdamOptimizerState state;
  EXPECT_EQ(state.step_count(), 0);
  EXPECT_EQ(state.first_moments().positions().rows(), 0);
  EXPECT_EQ(state.second_moments().positions().rows(), 0);
}

TEST(AdamOptimizerStateTest, KeepsTheFieldsItIsGiven) {
  AdamOptimizerState state;
  state.set_first_moments(MomentsOf(2, 1.0f));
  state.set_second_moments(MomentsOf(2, 10.0f));
  state.set_step_count(9);
  EXPECT_TRUE(RowIs(state.first_moments(), 1, 2.0f));
  EXPECT_TRUE(RowIs(state.second_moments(), 1, 11.0f));
  EXPECT_EQ(state.step_count(), 9);
  state.first_moments().positions()(0, 0) = 7.0f;
  EXPECT_FLOAT_EQ(state.first_moments().positions()(0, 0), 7.0f);
}

TEST(AdamOptimizerStateTest, AnEmptyStateIsValidButNotStarted) {
  const AdamOptimizerState state;
  EXPECT_TRUE(state.IsValid());
  EXPECT_FALSE(state.IsStarted());
}

TEST(AdamOptimizerStateTest, MomentsWithRowsAreStarted) {
  const AdamOptimizerState state = StartedState(3);
  EXPECT_TRUE(state.IsStarted());
  EXPECT_TRUE(state.IsValid());
}

TEST(AdamOptimizerStateTest, MismatchedRowsOrANegativeStepCountAreInvalid) {
  AdamOptimizerState state = StartedState(3);
  state.set_step_count(-1);
  EXPECT_FALSE(state.IsValid());
  state = StartedState(3);
  state.first_moments().logit_opacities() = Eigen::VectorXf::Zero(2);
  EXPECT_FALSE(state.first_moments().IsValid());
  EXPECT_FALSE(state.IsValid());
  state = StartedState(3);
  state.second_moments().sh_coefficients() = Eigen::MatrixXf::Zero(4, 3);
  EXPECT_FALSE(state.IsValid());
  state = StartedState(3);
  state.set_second_moments(MomentsOf(2, 10.0f));
  EXPECT_TRUE(state.second_moments().IsValid());
  EXPECT_FALSE(state.IsValid()) << "both moments cover the same rows";
}

}  // namespace phase::domain::splat
