#include "core/geometry/splatting/rasterization_input_validator.h"

namespace phase::core::geometry {

std::optional<RasterizationInputFailure> RasterizationInputValidator::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  if (!gaussians.IsValid()) {
    return RasterizationInputFailure::kInconsistentGaussians;
  }
  if (!camera.IsValid()) {
    return RasterizationInputFailure::kInvalidCamera;
  }
  if (settings.image_width() != camera.width() || settings.image_height() != camera.height()) {
    return RasterizationInputFailure::kImageSizeMismatch;
  }
  if (!(settings.min_alpha() >= 0.0f) || !(settings.max_alpha() > 0.0f) ||
      !(settings.max_alpha() <= 1.0f) || !(settings.transmittance_epsilon() >= 0.0f) ||
      !settings.background_rgb().allFinite()) {
    return RasterizationInputFailure::kSettingsOutOfRange;
  }
  return std::nullopt;
}

}  // namespace phase::core::geometry
