#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_RESIDENT_PARAMETER_BINDER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_RESIDENT_PARAMETER_BINDER_H_

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"

namespace phase::core::module {

class ResidentParameterBinder {
 public:
  static void Run(ports::SplatTrainingRasterizer& rasterizer, GaussianParameterStepState* state);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_RESIDENT_PARAMETER_BINDER_H_
