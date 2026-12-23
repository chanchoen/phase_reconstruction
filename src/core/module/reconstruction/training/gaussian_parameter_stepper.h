#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_PARAMETER_STEPPER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_PARAMETER_STEPPER_H_

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/module/reconstruction/training/iteration_gradients.h"
#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::module {

class GaussianParameterStepper {
 public:
  static void Run(const domain::splat::OptimizationSettings& settings, int iteration,
                  const IterationGradients& iteration_gradients,
                  const domain::splat::OptimizationLearningRates& learning_rates,
                  GaussianParameterStepState* state, GaussianTrainingParameters* parameters);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_PARAMETER_STEPPER_H_
