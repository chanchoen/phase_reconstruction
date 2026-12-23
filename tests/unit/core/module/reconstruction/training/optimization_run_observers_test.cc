#include "core/module/reconstruction/training/optimization_run_observers.h"

#include <gtest/gtest.h>

#include <memory>
#include <stop_token>

#include "scene_optimization_test_support.h"

namespace phase::core::module {

TEST(OptimizationRunObserversTest, StartsWithoutReportersOrAStopState) {
  const OptimizationRunObservers observers;
  EXPECT_FALSE(observers.stop_token().stop_possible());
  EXPECT_EQ(observers.progress_reporter(), nullptr);
  EXPECT_EQ(observers.iteration_reporter(), nullptr);
}

TEST(OptimizationRunObserversTest, KeepsTheFieldsItIsGiven) {
  std::stop_source stop_source;
  const std::shared_ptr<test_support::SceneOptimizationProgressRecorder> recorder =
      std::make_shared<test_support::SceneOptimizationProgressRecorder>();
  OptimizationRunObservers observers;
  observers.set_stop_token(stop_source.get_token());
  observers.set_progress_reporter(recorder);
  observers.set_iteration_reporter(recorder.get());
  stop_source.request_stop();
  EXPECT_TRUE(observers.stop_token().stop_requested());
  EXPECT_EQ(observers.progress_reporter(), recorder);
  EXPECT_EQ(observers.iteration_reporter(), recorder.get());
}

}  // namespace phase::core::module
