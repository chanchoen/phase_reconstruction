#include "core/module/reconstruction/training/optimization_iteration_reporter.h"

#include <chrono>
#include <cstddef>
#include <exception>
#include <utility>

#include "core/module/reconstruction/training/gaussian_mirror_synchronizer.h"

namespace phase::core::module {

OptimizationIterationReporter::OptimizationIterationReporter(
    const OptimizationRunObservers& observers, const domain::splat::OptimizationSettings& settings)
    : observers_(observers), settings_(settings) {}

void OptimizationIterationReporter::Run(int iteration, int total_iterations,
                                        const domain::splat::IterationReport& report,
                                        GaussianParameterStepState* step_state,
                                        domain::splat::GaussianSet* gaussians,
                                        OptimizationPreviewState* preview_state) const {
  observers_.progress_reporter()->ReportSteps(static_cast<std::size_t>(iteration + 1),
                                              static_cast<std::size_t>(total_iterations));
  if (observers_.iteration_reporter() == nullptr) {
    return;
  }
  observers_.iteration_reporter()->ReportIteration(report, total_iterations);
  if (IsPreviewDue(iteration, total_iterations, *preview_state)) {
    ReportSnapshot(iteration, step_state, gaussians, preview_state);
  }
}

bool OptimizationIterationReporter::IsPreviewDue(
    int iteration, int total_iterations, const OptimizationPreviewState& preview_state) const {
  return settings_.preview_interval_seconds() > 0.0 && iteration + 1 < total_iterations &&
         std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                       preview_state.last_snapshot_time())
                 .count() >= settings_.preview_interval_seconds();
}

void OptimizationIterationReporter::ReportSnapshot(int iteration,
                                                   GaussianParameterStepState* step_state,
                                                   domain::splat::GaussianSet* gaussians,
                                                   OptimizationPreviewState* preview_state) const {
  std::shared_ptr<const domain::splat::GaussianSet> snapshot = Snapshot(step_state, gaussians);
  if (snapshot != nullptr) {
    observers_.iteration_reporter()->ReportSnapshot(std::move(snapshot), iteration + 1);
  }
  preview_state->set_last_snapshot_time(std::chrono::steady_clock::now());
}

std::shared_ptr<const domain::splat::GaussianSet> OptimizationIterationReporter::Snapshot(
    GaussianParameterStepState* step_state, domain::splat::GaussianSet* gaussians) {
  try {
    GaussianMirrorSynchronizer::Run(step_state, gaussians);
    if (!gaussians->IsValid()) {
      return nullptr;
    }
    return std::make_shared<const domain::splat::GaussianSet>(*gaussians);
  } catch (const std::exception&) {
    return nullptr;
  }
}

}  // namespace phase::core::module
