#ifndef CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_MIRROR_SYNCHRONIZER_H_
#define CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_MIRROR_SYNCHRONIZER_H_

#include "core/module/reconstruction/training/gaussian_parameter_step_state.h"
#include "domain/splat/gaussian_set.h"

namespace phase::core::module {

class GaussianMirrorSynchronizer {
 public:
  static void Run(GaussianParameterStepState* state, domain::splat::GaussianSet* gaussians);
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_TRAINING_GAUSSIAN_MIRROR_SYNCHRONIZER_H_
