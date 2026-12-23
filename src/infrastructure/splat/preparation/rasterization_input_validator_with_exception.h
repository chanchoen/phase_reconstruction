#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_RASTERIZATION_INPUT_VALIDATOR_WITH_EXCEPTION_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_RASTERIZATION_INPUT_VALIDATOR_WITH_EXCEPTION_H_

#include "core/geometry/splatting/rasterization_input_validator.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"

namespace phase::infrastructure::splat {

class RasterizationInputValidatorWithException {
 public:
  static void Run(const domain::splat::GaussianSet& gaussians,
                  const domain::frame::PinholeCamera& camera,
                  const domain::splat::RenderSettings& settings);
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_RASTERIZATION_INPUT_VALIDATOR_WITH_EXCEPTION_H_
