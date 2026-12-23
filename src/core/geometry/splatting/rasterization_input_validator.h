#ifndef CORE_GEOMETRY_SPLATTING_RASTERIZATION_INPUT_VALIDATOR_H_
#define CORE_GEOMETRY_SPLATTING_RASTERIZATION_INPUT_VALIDATOR_H_

#include <optional>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"

namespace phase::core::geometry {

enum class RasterizationInputFailure {
  kInconsistentGaussians,
  kInvalidCamera,
  kImageSizeMismatch,
  kSettingsOutOfRange,
};

class RasterizationInputValidator {
 public:
  static std::optional<RasterizationInputFailure> Run(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_SPLATTING_RASTERIZATION_INPUT_VALIDATOR_H_
