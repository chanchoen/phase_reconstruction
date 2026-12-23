#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_ITERATION_RECOVERER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_ITERATION_RECOVERER_H_

#include <string>

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/module/reconstruction/training/iteration_outcome.h"
#include "core/module/reconstruction/training/iteration_stop.h"

namespace phase::core::module {
class OptimizationIterationRecoverer {
 public:
  static IterationOutcome Run(const IterationStop& iteration_stop,
                              GaussianParameterStepState* step_state,
                              GaussianTrainingParameters* parameters);

 private:
  static IterationOutcome Abort(const std::string& message);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_OPTIMIZATION_ITERATION_RECOVERER_H_
