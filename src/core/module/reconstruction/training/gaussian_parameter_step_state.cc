#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"

#include <utility>

namespace phase::core::module {

const std::unique_ptr<ports::GaussianParameterUpdater>& GaussianParameterStepState::device_updater()
    const {
  return device_updater_;
}

void GaussianParameterStepState::set_device_updater(
    std::unique_ptr<ports::GaussianParameterUpdater> device_updater) {
  device_updater_ = std::move(device_updater);
}

bool GaussianParameterStepState::is_device_loaded() const {
  return is_device_loaded_;
}

void GaussianParameterStepState::set_is_device_loaded(bool is_device_loaded) {
  is_device_loaded_ = is_device_loaded;
}

bool GaussianParameterStepState::is_mirror_stale() const {
  return is_mirror_stale_;
}

void GaussianParameterStepState::set_is_mirror_stale(bool is_mirror_stale) {
  is_mirror_stale_ = is_mirror_stale;
}

const SceneOptimizationStageFailure& GaussianParameterStepState::failure() const {
  return failure_;
}

SceneOptimizationStageFailure& GaussianParameterStepState::failure() {
  return failure_;
}

void GaussianParameterStepState::set_failure(const SceneOptimizationStageFailure& failure) {
  failure_ = failure;
}

}  // namespace phase::core::module
