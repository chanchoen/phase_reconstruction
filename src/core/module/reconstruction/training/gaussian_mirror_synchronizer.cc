#include "core/module/reconstruction/training/gaussian_mirror_synchronizer.h"

namespace phase::core::module {

void GaussianMirrorSynchronizer::Run(GaussianParameterStepState* state,
                                     domain::splat::GaussianSet* gaussians) {
  if (state->is_mirror_stale()) {
    state->device_updater()->ReadParameters(gaussians);
    state->set_is_mirror_stale(false);
  }
}

}  // namespace phase::core::module
