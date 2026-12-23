#include "core/ports/reconstruction/gaussian_parameter_updater.h"

#include <gtest/gtest.h>

namespace phase::core::ports {

TEST(StructureDensifyRequestTest, StartsAsANonStructureTickWithTheDefaultShape) {
  const StructureDensifyRequest request;
  EXPECT_FALSE(request.is_structure_tick());
  EXPECT_EQ(request.max_gaussian_count(), 0);
  EXPECT_EQ(request.gradient_threshold(), 0.0f);
  EXPECT_EQ(request.structure_gradient_threshold(), 0.0f);
  EXPECT_EQ(request.split_ratio(), 0.0f);
  EXPECT_EQ(request.prune_ratio(), 0.0f);
  EXPECT_EQ(request.split_power(), 0.5f);
  EXPECT_EQ(request.max_split_factor(), 2);
  EXPECT_EQ(request.child_scale_power(), 1.0f);
  EXPECT_EQ(request.min_opacity(), 0.005f);
  EXPECT_EQ(request.opacity_cap(), 1.0f);
  EXPECT_EQ(request.dense_scale(), 0.0f);
  EXPECT_EQ(request.big_scale(), 0.0f);
  EXPECT_EQ(request.seed(), 0u);
}

TEST(StructureDensifyRequestTest, KeepsTheFieldsItIsGiven) {
  StructureDensifyRequest request;
  request.set_is_structure_tick(true);
  request.set_max_gaussian_count(1000);
  request.set_gradient_threshold(0.25f);
  request.set_structure_gradient_threshold(0.125f);
  request.set_split_ratio(0.5f);
  request.set_prune_ratio(0.75f);
  request.set_split_power(2.0f);
  request.set_max_split_factor(4);
  request.set_child_scale_power(0.5f);
  request.set_min_opacity(0.25f);
  request.set_opacity_cap(0.875f);
  request.set_dense_scale(1.5f);
  request.set_big_scale(3.0f);
  request.set_seed(7u);
  EXPECT_TRUE(request.is_structure_tick());
  EXPECT_EQ(request.max_gaussian_count(), 1000);
  EXPECT_EQ(request.gradient_threshold(), 0.25f);
  EXPECT_EQ(request.structure_gradient_threshold(), 0.125f);
  EXPECT_EQ(request.split_ratio(), 0.5f);
  EXPECT_EQ(request.prune_ratio(), 0.75f);
  EXPECT_EQ(request.split_power(), 2.0f);
  EXPECT_EQ(request.max_split_factor(), 4);
  EXPECT_EQ(request.child_scale_power(), 0.5f);
  EXPECT_EQ(request.min_opacity(), 0.25f);
  EXPECT_EQ(request.opacity_cap(), 0.875f);
  EXPECT_EQ(request.dense_scale(), 1.5f);
  EXPECT_EQ(request.big_scale(), 3.0f);
  EXPECT_EQ(request.seed(), 7u);
}

TEST(StructureDensifyOutcomeTest, StartsWithZeroCounts) {
  const StructureDensifyOutcome outcome;
  EXPECT_EQ(outcome.gaussian_count(), 0);
  EXPECT_EQ(outcome.pruned_count(), 0);
  EXPECT_EQ(outcome.added_count(), 0);
  EXPECT_EQ(outcome.grown_count(), 0);
  EXPECT_EQ(outcome.requested_added_count(), 0);
}

TEST(StructureDensifyOutcomeTest, KeepsTheFieldsItIsGiven) {
  StructureDensifyOutcome outcome;
  outcome.set_gaussian_count(10);
  outcome.set_pruned_count(2);
  outcome.set_added_count(3);
  outcome.set_grown_count(4);
  outcome.set_requested_added_count(5);
  EXPECT_EQ(outcome.gaussian_count(), 10);
  EXPECT_EQ(outcome.pruned_count(), 2);
  EXPECT_EQ(outcome.added_count(), 3);
  EXPECT_EQ(outcome.grown_count(), 4);
  EXPECT_EQ(outcome.requested_added_count(), 5);
}

}  // namespace phase::core::ports
