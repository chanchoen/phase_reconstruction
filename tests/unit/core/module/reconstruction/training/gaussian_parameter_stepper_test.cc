#include "core/module/reconstruction/training/gaussian_parameter_stepper.h"

#include <gtest/gtest.h>

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/module/reconstruction/training/iteration_gradients.h"
#include "domain/splat/optimization_settings.h"
#include "parameter_step_test_support.h"
#include "scene_optimization_test_support.h"

namespace phase::core::module {

TEST(GaussianParameterStepperTest, DeviceStepGoesToTheDeviceUpdaterAndLeavesTheMirrorStale) {
  domain::splat::OptimizationSettings settings;
  test_support::UpdaterCalls calls;
  GaussianParameterStepState state = test_support::MakeDeviceStepState(&calls);
  GaussianTrainingParameters parameters = test_support::MakeStepParameters();
  const GaussianTrainingParameters before = parameters;
  GaussianParameterStepper::Run(settings, 0, IterationGradients(),
                                domain::splat::OptimizationLearningRates(), &state, &parameters);
  EXPECT_EQ(calls.step_count, 1);
  EXPECT_EQ(calls.read_parameters_count, 0) << "the mirror waits for the next sync";
  EXPECT_TRUE(state.is_mirror_stale());
  EXPECT_EQ(parameters.gaussians().positions(), before.gaussians().positions());
  GaussianParameterStepper::Run(settings, 1, IterationGradients(),
                                domain::splat::OptimizationLearningRates(), &state, &parameters);
  EXPECT_EQ(calls.step_count, 2);
  EXPECT_EQ(calls.read_parameters_count, 0);
}

}  // namespace phase::core::module
