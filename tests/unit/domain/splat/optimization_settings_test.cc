#include "domain/splat/optimization_settings.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

namespace phase::domain::splat {

TEST(OptimizationLearningRatesTest, StartsAtZero) {
  const OptimizationLearningRates rates;
  EXPECT_FLOAT_EQ(rates.position(), 0.0f);
  EXPECT_FLOAT_EQ(rates.log_scale(), 0.0f);
  EXPECT_FLOAT_EQ(rates.rotation(), 0.0f);
  EXPECT_FLOAT_EQ(rates.logit_opacity(), 0.0f);
  EXPECT_FLOAT_EQ(rates.sh_dc(), 0.0f);
  EXPECT_FLOAT_EQ(rates.sh_rest(), 0.0f);
}

TEST(OptimizationLearningRatesTest, KeepsTheRatesItIsGiven) {
  OptimizationLearningRates rates;
  rates.set_position(1.0f);
  rates.set_log_scale(2.0f);
  rates.set_rotation(3.0f);
  rates.set_logit_opacity(4.0f);
  rates.set_sh_dc(5.0f);
  rates.set_sh_rest(6.0f);
  EXPECT_FLOAT_EQ(rates.position(), 1.0f);
  EXPECT_FLOAT_EQ(rates.log_scale(), 2.0f);
  EXPECT_FLOAT_EQ(rates.rotation(), 3.0f);
  EXPECT_FLOAT_EQ(rates.logit_opacity(), 4.0f);
  EXPECT_FLOAT_EQ(rates.sh_dc(), 5.0f);
  EXPECT_FLOAT_EQ(rates.sh_rest(), 6.0f);
}

TEST(AdamHyperparametersTest, HoldsTheUsualAdamConstants) {
  EXPECT_FLOAT_EQ(AdamHyperparameters::kBeta1_, 0.9f);
  EXPECT_FLOAT_EQ(AdamHyperparameters::kBeta2_, 0.999f);
  EXPECT_FLOAT_EQ(AdamHyperparameters::kEpsilon_, 1e-15f);
}

TEST(OptimizationSettingsTest, StartsWithTheDefaultBudgetAndFullShDegree) {
  const OptimizationSettings settings;
  EXPECT_EQ(settings.max_iterations(), 30000);
  EXPECT_EQ(settings.max_gaussian_count(), OptimizationSettings::kDefaultMaxGaussianCount_);
  EXPECT_EQ(settings.max_sh_degree(), GaussianSet::kMaxShDegree_);
  EXPECT_EQ(settings.random_seed(), 0u);
  EXPECT_FALSE(settings.enable_pose_refinement());
  EXPECT_FLOAT_EQ(settings.pose_learning_rate(), 1e-4f);
  EXPECT_EQ(settings.memory_budget_bytes(), 0u);
  EXPECT_DOUBLE_EQ(settings.preview_interval_seconds(), 0.0);
}

TEST(OptimizationSettingsTest, KeepsTheFieldsItIsGiven) {
  OptimizationSettings settings;
  settings.set_max_iterations(500);
  settings.set_max_gaussian_count(2000);
  settings.set_max_sh_degree(1);
  settings.set_random_seed(std::uint32_t{42});
  settings.set_enable_pose_refinement(true);
  settings.set_pose_learning_rate(1e-3f);
  settings.set_memory_budget_bytes(std::size_t{1} << 30);
  settings.set_preview_interval_seconds(2.5);
  EXPECT_EQ(settings.max_iterations(), 500);
  EXPECT_EQ(settings.max_gaussian_count(), 2000);
  EXPECT_EQ(settings.max_sh_degree(), 1);
  EXPECT_EQ(settings.random_seed(), 42u);
  EXPECT_TRUE(settings.enable_pose_refinement());
  EXPECT_FLOAT_EQ(settings.pose_learning_rate(), 1e-3f);
  EXPECT_EQ(settings.memory_budget_bytes(), std::size_t{1} << 30);
  EXPECT_DOUBLE_EQ(settings.preview_interval_seconds(), 2.5);
}

}  // namespace phase::domain::splat
