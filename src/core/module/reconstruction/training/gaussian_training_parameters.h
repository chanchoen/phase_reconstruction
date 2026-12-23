#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_TRAINING_PARAMETERS_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_TRAINING_PARAMETERS_H_

#include <vector>

#include "core/geometry/optimization/camera_pose_updater_with_adam.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/adam_optimizer_state.h"
#include "domain/splat/gaussian_set.h"

namespace phase::core::module {

class GaussianTrainingParameters {
 public:
  const domain::splat::GaussianSet& gaussians() const;
  domain::splat::GaussianSet& gaussians();
  void set_gaussians(const domain::splat::GaussianSet& gaussians);
  const std::vector<domain::frame::PinholeCamera>& cameras() const;
  std::vector<domain::frame::PinholeCamera>& cameras();
  void set_cameras(const std::vector<domain::frame::PinholeCamera>& cameras);
  const std::vector<geometry::CameraPoseAdamState>& pose_states() const;
  std::vector<geometry::CameraPoseAdamState>& pose_states();
  void set_pose_states(const std::vector<geometry::CameraPoseAdamState>& pose_states);
  const domain::splat::AdamOptimizerState& optimizer_state() const;
  domain::splat::AdamOptimizerState& optimizer_state();
  void set_optimizer_state(const domain::splat::AdamOptimizerState& optimizer_state);

 private:
  domain::splat::GaussianSet gaussians_;
  std::vector<domain::frame::PinholeCamera> cameras_;
  std::vector<geometry::CameraPoseAdamState> pose_states_;
  domain::splat::AdamOptimizerState optimizer_state_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_TRAINING_PARAMETERS_H_
