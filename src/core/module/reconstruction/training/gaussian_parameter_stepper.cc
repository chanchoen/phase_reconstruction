#include "core/module/reconstruction/training/gaussian_parameter_stepper.h"

#include "core/geometry/optimization/training_schedule_calculator.h"

namespace phase::core::module {

void GaussianParameterStepper::Run(const domain::splat::OptimizationSettings& settings,
                                   int iteration, const IterationGradients& iteration_gradients,
                                   const domain::splat::OptimizationLearningRates& learning_rates,
                                   GaussianParameterStepState* state,
                                   GaussianTrainingParameters* parameters) {
  ports::GaussianParameterUpdater& device_updater = *state->device_updater();
  device_updater.LimitShDegree(geometry::TrainingScheduleCalculator::CalculateActiveShDegree(
      settings, parameters->gaussians().sh_degree(), iteration));
  device_updater.Step(iteration_gradients.gradients(), learning_rates);
  state->set_is_mirror_stale(true);
}

}  // namespace phase::core::module
