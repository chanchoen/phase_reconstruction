#include "core/module/reconstruction/training/optimization_iteration_recoverer.h"

#include <exception>

#include "core/module/reconstruction/training/gaussian_mirror_synchronizer.h"

namespace phase::core::module {

IterationOutcome OptimizationIterationRecoverer::Run(const IterationStop& iteration_stop,
                                                     GaussianParameterStepState* step_state,
                                                     GaussianTrainingParameters* parameters) {
  try {
    GaussianMirrorSynchronizer::Run(step_state, &parameters->gaussians());
  } catch (const std::exception&) {
    return Abort(iteration_stop.unrecovered_message());
  }
  IterationOutcome outcome;
  outcome.set_stop(iteration_stop.stop());
  outcome.set_stop_message(iteration_stop.message());
  outcome.set_kept_iteration_count(iteration_stop.iteration());
  return outcome;
}

IterationOutcome OptimizationIterationRecoverer::Abort(const std::string& message) {
  IterationOutcome outcome;
  outcome.set_stop(SceneOptimizationStop::kAborted);
  outcome.set_stop_message(message);
  return outcome;
}

}  // namespace phase::core::module
