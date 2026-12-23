#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"

#include <gtest/gtest.h>

#include <memory>
#include <utility>

#include "parameter_step_test_support.h"

namespace phase::core::module {

TEST(GaussianParameterStepStateTest, StartsWithoutAnUpdaterAndWithoutAFailure) {
  const GaussianParameterStepState state;
  EXPECT_EQ(state.device_updater(), nullptr);
  EXPECT_FALSE(state.is_device_loaded());
  EXPECT_FALSE(state.is_mirror_stale());
  EXPECT_FALSE(state.failure().failure().has_value());
}

TEST(GaussianParameterStepStateTest, KeepsTheFieldsItIsGiven) {
  test_support::UpdaterCalls calls;
  std::unique_ptr<ports::GaussianParameterUpdater> updater =
      std::make_unique<test_support::RecordingParameterUpdater>(&calls);
  const ports::GaussianParameterUpdater* updater_address = updater.get();
  SceneOptimizationStageFailure failure;
  failure.set_view_index(3);
  GaussianParameterStepState state;
  state.set_device_updater(std::move(updater));
  state.set_is_device_loaded(true);
  state.set_is_mirror_stale(true);
  state.set_failure(failure);
  EXPECT_EQ(state.device_updater().get(), updater_address);
  EXPECT_TRUE(state.is_device_loaded());
  EXPECT_TRUE(state.is_mirror_stale());
  EXPECT_EQ(state.failure().view_index(), 3u);
}

TEST(GaussianParameterStepStateTest, EditsTheFailureInPlace) {
  GaussianParameterStepState state;
  state.failure().set_failure(domain::splat::SceneOptimizationFailure::kInvalidPoseUpdate);
  EXPECT_EQ(state.failure().failure(), domain::splat::SceneOptimizationFailure::kInvalidPoseUpdate);
}

}  // namespace phase::core::module
