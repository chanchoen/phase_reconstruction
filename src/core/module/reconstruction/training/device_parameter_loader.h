#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_DEVICE_PARAMETER_LOADER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_DEVICE_PARAMETER_LOADER_H_

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/module/reconstruction/training/gaussian_training_parameters.h"

namespace phase::core::module {

class DeviceParameterLoader {
 public:
  static bool Run(const GaussianTrainingParameters& parameters, GaussianParameterStepState* state);

 private:
  static bool IsLoadPending(const GaussianParameterStepState& state);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_DEVICE_PARAMETER_LOADER_H_
