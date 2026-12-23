#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_SET_TRAINER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_SET_TRAINER_H_

#include <cstddef>
#include <memory>
#include <optional>
#include <random>
#include <stop_token>
#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/cache/view_image_cache.h"
#include "core/geometry/optimization/structure_densification_schedule_calculator.h"
#include "core/geometry/subset_selection/view_visit_scheduler.h"
#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/module/reconstruction/training/growth_memory_budget_checker.h"
#include "core/module/reconstruction/training/iteration_gradient_evaluator.h"
#include "core/module/reconstruction/training/iteration_gradients.h"
#include "core/module/reconstruction/training/iteration_outcome.h"
#include "core/module/reconstruction/training/optimization_memory_state.h"
#include "core/module/reconstruction/training/optimization_preview_state.h"
#include "core/module/reconstruction/training/optimization_run_observers.h"
#include "core/module/reconstruction/training/scene_optimization_result.h"
#include "core/module/reconstruction/training/scene_optimization_stage_failure.h"
#include "core/ports/common/null_progress_reporter.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/optimization_progress_reporter.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/iteration_report.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::module {
class GaussianSetTrainer {
 public:
  static std::shared_ptr<SceneOptimizationResult> Run(
      const domain::splat::GaussianSet& initial_gaussians,
      const std::vector<domain::frame::OptimizationView>& views,
      const domain::splat::OptimizationSettings& settings,
      std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
      std::shared_ptr<cache::ViewImageCache> view_image_cache, std::stop_token stop_token = {},
      std::shared_ptr<ports::ProgressReporter> progress_reporter =
          std::make_shared<ports::NullProgressReporter>(),
      ports::OptimizationProgressReporter* iteration_reporter = nullptr);

  static constexpr float kPositionLearningRate_ = 1.6e-4f;
  static constexpr float kFinalPositionLearningRate_ = 1.6e-6f;
  static constexpr float kLogScaleLearningRate_ = 5e-3f;
  static constexpr float kRotationLearningRate_ = 1e-3f;
  static constexpr float kLogitOpacityLearningRate_ = 5e-2f;
  static constexpr float kShDcLearningRate_ = 2.5e-3f;
  static constexpr float kShRestLearningRate_ = 2.5e-3f / 20.0f;

 private:
  GaussianSetTrainer(const domain::splat::GaussianSet& initial_gaussians,
                     const std::vector<domain::frame::OptimizationView>& views,
                     const domain::splat::OptimizationSettings& settings,
                     std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer,
                     std::shared_ptr<cache::ViewImageCache> view_image_cache);

  static std::optional<domain::splat::SceneOptimizationFailure> FindInputFailure(
      const domain::splat::GaussianSet& initial_gaussians,
      const std::vector<domain::frame::OptimizationView>& views,
      const domain::splat::OptimizationSettings& settings);
  static std::optional<domain::splat::SceneOptimizationFailure> FindViewFailure(
      const domain::frame::OptimizationView& view);
  static bool IsValidSettings(const domain::splat::OptimizationSettings& settings);
  static GaussianTrainingParameters CreateParameters(
      const domain::splat::GaussianSet& initial_gaussians,
      const std::vector<domain::frame::OptimizationView>& views);
  static GaussianParameterStepState CreateStepState(ports::SplatTrainingRasterizer& rasterizer);
  static OptimizationRunObservers CreateObservers(
      std::stop_token stop_token, std::shared_ptr<ports::ProgressReporter> progress_reporter,
      ports::OptimizationProgressReporter* explicit_iteration_reporter);

  void ApplyMemoryBudget(const domain::splat::GaussianSet& initial_gaussians,
                         SceneOptimizationResult* result);
  void OptimizeAndReleaseMemory(const OptimizationRunObservers& observers,
                                SceneOptimizationResult* result);
  void Optimize(const OptimizationRunObservers& observers, SceneOptimizationResult* result);
  void RunIterations(const OptimizationRunObservers& observers, SceneOptimizationResult* result);
  void RecordStop(IterationOutcome outcome, SceneOptimizationResult* result) const;
  SceneOptimizationStageFailure FindStageFailure() const;
  void CollectResult(SceneOptimizationResult* result);
  static void CollectMemoryAdvice(OptimizationMemoryState* memory_state,
                                  SceneOptimizationResult* result);
  static void MoveFiniteGaussians(GaussianTrainingParameters* parameters,
                                  SceneOptimizationResult* result);
  static std::vector<Eigen::Index> CalculateFiniteRows(const domain::splat::GaussianSet& gaussians);
  static bool IsFiniteRow(const domain::splat::GaussianSet& gaussians, Eigen::Index row);

  IterationOutcome RunIteration(int iteration);
  IterationOutcome EndRun(SceneOptimizationStop stop, const std::string& message,
                          const std::string& unrecovered_message, int iteration);
  static IterationOutcome Complete(domain::splat::IterationReport report);
  static IterationOutcome Abort(const std::string& message);
  std::optional<IterationGradients> CalculateIterationGradients(int iteration);
  void LoadDeviceParameters();
  std::optional<domain::splat::IterationReport> UpdateIteration(
      int iteration, const IterationGradients& iteration_gradients);
  static domain::splat::OptimizationLearningRates CalculateLearningRates(int max_iterations,
                                                                         float scene_scale,
                                                                         int iteration);
  bool StepParameters(int iteration, const IterationGradients& iteration_gradients,
                      const domain::splat::OptimizationLearningRates& learning_rates);
  void ControlDensity(int iteration, const geometry::StructureDensificationEvents& events,
                      domain::splat::IterationReport* report);
  void ResizeMirror(int gaussian_count);
  void CheckGrowthMemory(int iteration);
  void ApplyMemoryCap();
  void FillIterationReport(int iteration, const IterationGradients& iteration_gradients,
                           domain::splat::IterationReport* report) const;

  static constexpr float kOpacityResetDecay_ = 0.1f;
  static constexpr float kGradientThreshold_ = 0.0003f;
  static constexpr float kStructureGradientThreshold_ = 0.000005f;
  static constexpr float kSplitRatio_ = 0.64f;
  static constexpr float kPruneRatio_ = 0.8f;
  static constexpr float kSplitPower_ = 0.5f;
  static constexpr int kMaxSplitFactor_ = 2;
  static constexpr float kChildScalePower_ = 1.0f;
  static constexpr float kOpacityCap_ = 0.8f;
  static constexpr float kDenseScale_ = 0.001f;
  static constexpr float kBigScale_ = 1.0f;
  static constexpr float kMinOpacity_ = 0.005f;
  static constexpr float kKeepFraction_ = 0.75f;
  static constexpr const char* kOutOfHostMemoryMessage_ =
      "The scene optimization ran out of host memory.";

  const std::vector<domain::frame::OptimizationView>& views_;
  const domain::splat::OptimizationSettings& settings_;
  std::shared_ptr<ports::SplatTrainingRasterizer> rasterizer_;
  std::shared_ptr<cache::ViewImageCache> view_image_cache_;
  GaussianTrainingParameters parameters_;
  std::mt19937 random_engine_;
  geometry::ViewVisitScheduler view_scheduler_;
  float scene_scale_;
  int max_gaussian_count_ = 0;
  SceneOptimizationStageFailure gradient_failure_;
  IterationGradientEvaluator gradient_calculator_;
  GaussianParameterStepState step_state_;
  OptimizationMemoryState memory_state_;
  GrowthMemoryBudgetChecker growth_memory_checker_;
  OptimizationPreviewState preview_state_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_SET_TRAINER_H_
