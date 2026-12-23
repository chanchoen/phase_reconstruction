#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_CAMERA_POSE_STEPPER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_CAMERA_POSE_STEPPER_H_

#include "core/module/reconstruction/training/gaussian_training_parameters.h"
#include "core/module/reconstruction/training/iteration_gradients.h"
#include "core/module/reconstruction/training/scene_optimization_stage_failure.h"
#include "domain/splat/optimization_settings.h"

namespace phase::core::module {

class CameraPoseStepper {
 public:
  static bool Run(const domain::splat::OptimizationSettings& settings,
                  const IterationGradients& iteration_gradients,
                  GaussianTrainingParameters* parameters, SceneOptimizationStageFailure* failure);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_CAMERA_POSE_STEPPER_H_
