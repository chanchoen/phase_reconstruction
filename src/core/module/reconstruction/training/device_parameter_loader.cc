#include "core/module/reconstruction/training/device_parameter_loader.h"

namespace phase::core::module {

bool DeviceParameterLoader::Run(const GaussianTrainingParameters& parameters,
                                GaussianParameterStepState* state) {
  if (!IsLoadPending(*state)) {
    return false;
  }
  state->device_updater()->Load(parameters.gaussians(), parameters.optimizer_state());
  state->set_is_device_loaded(true);
  return true;
}

bool DeviceParameterLoader::IsLoadPending(const GaussianParameterStepState& state) {
  return !state.is_device_loaded();
}

}  // namespace phase::core::module
