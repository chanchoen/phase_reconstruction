#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_ITERATION_REPORTER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_ITERATION_REPORTER_H_

#include <memory>

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/optimization_preview_state.h"
#include "core/module/reconstruction/training/optimization_run_observers.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/iteration_report.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::module {

class OptimizationIterationReporter {
 public:
  OptimizationIterationReporter(const OptimizationRunObservers& observers,
                                const domain::splat::OptimizationSettings& settings);

  void Run(int iteration, int total_iterations, const domain::splat::IterationReport& report,
           GaussianParameterStepState* step_state, domain::splat::GaussianSet* gaussians,
           OptimizationPreviewState* preview_state) const;

 private:
  bool IsPreviewDue(int iteration, int total_iterations,
                    const OptimizationPreviewState& preview_state) const;
  void ReportSnapshot(int iteration, GaussianParameterStepState* step_state,
                      domain::splat::GaussianSet* gaussians,
                      OptimizationPreviewState* preview_state) const;
  static std::shared_ptr<const domain::splat::GaussianSet> Snapshot(
      GaussianParameterStepState* step_state, domain::splat::GaussianSet* gaussians);

  const OptimizationRunObservers& observers_;
  const domain::splat::OptimizationSettings& settings_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_ITERATION_REPORTER_H_
