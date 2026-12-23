#include "core/module/reconstruction/training/camera_pose_stepper.h"

#include <cstddef>

#include "core/geometry/optimization/camera_pose_updater_with_adam.h"

namespace phase::core::module {

bool CameraPoseStepper::Run(const domain::splat::OptimizationSettings& settings,
                            const IterationGradients& iteration_gradients,
                            GaussianTrainingParameters* parameters,
                            SceneOptimizationStageFailure* failure) {
  if (!settings.enable_pose_refinement()) {
    return true;
  }
  const std::size_t view_slot = static_cast<std::size_t>(iteration_gradients.view_index());
  if (!geometry::CameraPoseUpdaterWithAdam::Run(
          iteration_gradients.gradients().camera_pose(), settings.pose_learning_rate(),
          &parameters->pose_states()[view_slot], &parameters->cameras()[view_slot])) {
    failure->set_failure(domain::splat::SceneOptimizationFailure::kInvalidPoseUpdate);
    return false;
  }
  return true;
}

}  // namespace phase::core::module
