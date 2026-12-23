#include "core/module/reconstruction/training/resident_parameter_binder.h"

#include <stdexcept>

namespace phase::core::module {

void ResidentParameterBinder::Run(ports::SplatTrainingRasterizer& rasterizer,
                                  GaussianParameterStepState* state) {
  if (!rasterizer.BindResidentParameters(state->device_updater().get())) {
    throw std::logic_error("The training rasterizer cannot draw its own updater's parameters.");
  }
}

}  // namespace phase::core::module
