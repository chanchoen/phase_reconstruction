#include "core/module/reconstruction/training/camera_pose_stepper.h"

#include <gtest/gtest.h>

#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/module/reconstruction/training/iteration_gradients.h"
#include "core/module/reconstruction/training/scene_optimization_stage_failure.h"
#include "domain/splat/optimization_settings.h"
#include "parameter_step_test_support.h"

namespace phase::core::module {

TEST(CameraPoseStepperTest, CamerasStayWithoutPoseRefinement) {
  domain::splat::OptimizationSettings settings;
  SceneOptimizationStageFailure failure;
  GaussianTrainingParameters parameters = test_support::MakeStepParameters();
  IterationGradients iteration_gradients;
  iteration_gradients.gradients().camera_pose().setConstant(1.0f);
  EXPECT_TRUE(CameraPoseStepper::Run(settings, iteration_gradients, &parameters, &failure));
  EXPECT_EQ(parameters.cameras()[0].translation_camera_from_world(),
            test_support::MakeStepParameters().cameras()[0].translation_camera_from_world());
  EXPECT_FALSE(failure.failure().has_value());
}

}  // namespace phase::core::module
