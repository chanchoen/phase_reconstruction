#include "core/module/reconstruction/training/gaussian_training_parameters.h"

namespace phase::core::module {

const domain::splat::GaussianSet& GaussianTrainingParameters::gaussians() const {
  return gaussians_;
}

domain::splat::GaussianSet& GaussianTrainingParameters::gaussians() {
  return gaussians_;
}

void GaussianTrainingParameters::set_gaussians(const domain::splat::GaussianSet& gaussians) {
  gaussians_ = gaussians;
}

const std::vector<domain::frame::PinholeCamera>& GaussianTrainingParameters::cameras() const {
  return cameras_;
}

std::vector<domain::frame::PinholeCamera>& GaussianTrainingParameters::cameras() {
  return cameras_;
}

void GaussianTrainingParameters::set_cameras(
    const std::vector<domain::frame::PinholeCamera>& cameras) {
  cameras_ = cameras;
}

const std::vector<geometry::CameraPoseAdamState>& GaussianTrainingParameters::pose_states() const {
  return pose_states_;
}

std::vector<geometry::CameraPoseAdamState>& GaussianTrainingParameters::pose_states() {
  return pose_states_;
}

void GaussianTrainingParameters::set_pose_states(
    const std::vector<geometry::CameraPoseAdamState>& pose_states) {
  pose_states_ = pose_states;
}

const domain::splat::AdamOptimizerState& GaussianTrainingParameters::optimizer_state() const {
  return optimizer_state_;
}

domain::splat::AdamOptimizerState& GaussianTrainingParameters::optimizer_state() {
  return optimizer_state_;
}

void GaussianTrainingParameters::set_optimizer_state(
    const domain::splat::AdamOptimizerState& optimizer_state) {
  optimizer_state_ = optimizer_state;
}

}  // namespace phase::core::module
