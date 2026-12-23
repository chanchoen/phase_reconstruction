#include "core/module/reconstruction/training/scene_optimization_stage_failure.h"

#include <gtest/gtest.h>

namespace phase::core::module {

TEST(SceneOptimizationStageFailureTest, StartsWithoutAFailure) {
  const SceneOptimizationStageFailure failure;
  EXPECT_FALSE(failure.failure().has_value());
  EXPECT_EQ(failure.view_index(), 0u);
  EXPECT_FALSE(failure.render_failure().has_value());
}

TEST(SceneOptimizationStageFailureTest, KeepsTheFieldsItIsGiven) {
  SceneOptimizationStageFailure failure;
  failure.set_failure(domain::splat::SceneOptimizationFailure::kViewWithoutTarget);
  failure.set_view_index(2);
  failure.set_render_failure(geometry::RasterizationInputFailure::kSettingsOutOfRange);
  EXPECT_EQ(failure.failure(), domain::splat::SceneOptimizationFailure::kViewWithoutTarget);
  EXPECT_EQ(failure.view_index(), 2u);
  EXPECT_EQ(failure.render_failure(), geometry::RasterizationInputFailure::kSettingsOutOfRange);
}

}  // namespace phase::core::module
