#include "core/module/reconstruction/training/optimization_iteration_reporter.h"

#include <gtest/gtest.h>

#include <chrono>
#include <memory>

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/module/reconstruction/training/optimization_preview_state.h"
#include "core/module/reconstruction/training/optimization_run_observers.h"
#include "domain/splat/iteration_report.h"
#include "domain/splat/optimization_settings.h"
#include "scene_optimization_test_support.h"
#include "training_parameters_test_support.h"

namespace phase::core::module {

struct IteratingReport {
  static constexpr int kGaussianCount_ = 3;
  static constexpr int kTotalIterations_ = 4;
  static constexpr double kPreviewIntervalSeconds_ = 1.0e-9;
  static constexpr double kLongPreviewIntervalSeconds_ = 3600.0;
};

static OptimizationRunObservers MakeObservers(
    const std::shared_ptr<test_support::SceneOptimizationProgressRecorder>& recorder,
    bool has_iteration_reporter) {
  OptimizationRunObservers observers;
  observers.set_progress_reporter(recorder);
  observers.set_iteration_reporter(has_iteration_reporter ? recorder.get() : nullptr);
  return observers;
}

TEST(OptimizationIterationReporterTest, ReportsTheStepFractionAndTheIteration) {
  std::shared_ptr<test_support::SceneOptimizationProgressRecorder> recorder =
      std::make_shared<test_support::SceneOptimizationProgressRecorder>();
  const OptimizationRunObservers observers = MakeObservers(recorder, true);
  const domain::splat::OptimizationSettings settings;
  GaussianParameterStepState step_state;
  GaussianTrainingParameters parameters =
      test_support::MakeTrainingParameters(IteratingReport::kGaussianCount_);
  OptimizationPreviewState preview_state;
  domain::splat::IterationReport report;
  report.set_iteration(1);
  OptimizationIterationReporter(observers, settings)
      .Run(1, IteratingReport::kTotalIterations_, report, &step_state, &parameters.gaussians(),
           &preview_state);
  ASSERT_EQ(recorder->fractions.size(), 1u);
  EXPECT_FLOAT_EQ(recorder->fractions[0], 0.5f);
  ASSERT_EQ(recorder->reports.size(), 1u);
  EXPECT_EQ(recorder->reports[0].iteration(), 1);
  EXPECT_EQ(recorder->totals[0], IteratingReport::kTotalIterations_);
  EXPECT_TRUE(recorder->snapshots.empty());
}

TEST(OptimizationIterationReporterTest, WithoutAnIterationReporterOnlyTheFractionIsReported) {
  std::shared_ptr<test_support::SceneOptimizationProgressRecorder> recorder =
      std::make_shared<test_support::SceneOptimizationProgressRecorder>();
  const OptimizationRunObservers observers = MakeObservers(recorder, false);
  domain::splat::OptimizationSettings settings;
  settings.set_preview_interval_seconds(IteratingReport::kPreviewIntervalSeconds_);
  GaussianParameterStepState step_state;
  GaussianTrainingParameters parameters =
      test_support::MakeTrainingParameters(IteratingReport::kGaussianCount_);
  OptimizationPreviewState preview_state;
  OptimizationIterationReporter(observers, settings)
      .Run(0, IteratingReport::kTotalIterations_, domain::splat::IterationReport(), &step_state,
           &parameters.gaussians(), &preview_state);
  EXPECT_EQ(recorder->fractions.size(), 1u);
  EXPECT_TRUE(recorder->reports.empty());
  EXPECT_TRUE(recorder->snapshots.empty());
}

TEST(OptimizationIterationReporterTest, ADuePreviewSendsASnapshotAndRestartsTheInterval) {
  std::shared_ptr<test_support::SceneOptimizationProgressRecorder> recorder =
      std::make_shared<test_support::SceneOptimizationProgressRecorder>();
  const OptimizationRunObservers observers = MakeObservers(recorder, true);
  domain::splat::OptimizationSettings settings;
  settings.set_preview_interval_seconds(IteratingReport::kPreviewIntervalSeconds_);
  GaussianParameterStepState step_state;
  GaussianTrainingParameters parameters =
      test_support::MakeTrainingParameters(IteratingReport::kGaussianCount_);
  OptimizationPreviewState preview_state;
  const std::chrono::steady_clock::time_point before = std::chrono::steady_clock::now();
  OptimizationIterationReporter(observers, settings)
      .Run(1, IteratingReport::kTotalIterations_, domain::splat::IterationReport(), &step_state,
           &parameters.gaussians(), &preview_state);
  ASSERT_EQ(recorder->snapshots.size(), 1u);
  EXPECT_EQ(recorder->snapshot_iterations[0], 2);
  EXPECT_EQ(recorder->snapshots[0]->size(), IteratingReport::kGaussianCount_);
  EXPECT_GE(preview_state.last_snapshot_time(), before);
}

TEST(OptimizationIterationReporterTest, TheLastIterationSendsNoPreview) {
  std::shared_ptr<test_support::SceneOptimizationProgressRecorder> recorder =
      std::make_shared<test_support::SceneOptimizationProgressRecorder>();
  const OptimizationRunObservers observers = MakeObservers(recorder, true);
  domain::splat::OptimizationSettings settings;
  settings.set_preview_interval_seconds(IteratingReport::kPreviewIntervalSeconds_);
  GaussianParameterStepState step_state;
  GaussianTrainingParameters parameters =
      test_support::MakeTrainingParameters(IteratingReport::kGaussianCount_);
  OptimizationPreviewState preview_state;
  OptimizationIterationReporter(observers, settings)
      .Run(IteratingReport::kTotalIterations_ - 1, IteratingReport::kTotalIterations_,
           domain::splat::IterationReport(), &step_state, &parameters.gaussians(), &preview_state);
  EXPECT_TRUE(recorder->snapshots.empty());
  EXPECT_FLOAT_EQ(recorder->fractions.back(), 1.0f);
}

TEST(OptimizationIterationReporterTest, APreviewIsNotDueBeforeTheIntervalPasses) {
  std::shared_ptr<test_support::SceneOptimizationProgressRecorder> recorder =
      std::make_shared<test_support::SceneOptimizationProgressRecorder>();
  const OptimizationRunObservers observers = MakeObservers(recorder, true);
  domain::splat::OptimizationSettings settings;
  settings.set_preview_interval_seconds(IteratingReport::kLongPreviewIntervalSeconds_);
  GaussianParameterStepState step_state;
  GaussianTrainingParameters parameters =
      test_support::MakeTrainingParameters(IteratingReport::kGaussianCount_);
  OptimizationPreviewState preview_state;
  preview_state.set_last_snapshot_time(std::chrono::steady_clock::now());
  OptimizationIterationReporter(observers, settings)
      .Run(0, IteratingReport::kTotalIterations_, domain::splat::IterationReport(), &step_state,
           &parameters.gaussians(), &preview_state);
  EXPECT_TRUE(recorder->snapshots.empty());
}

}  // namespace phase::core::module
