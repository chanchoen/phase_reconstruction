#include "infrastructure/splat/preparation/rasterization_input_validator_with_exception.h"

#include <optional>
#include <stdexcept>

#include "core/io/label/rasterization_input_failure_text_converter.h"

namespace phase::infrastructure::splat {

void RasterizationInputValidatorWithException::Run(const domain::splat::GaussianSet& gaussians,
                                                   const domain::frame::PinholeCamera& camera,
                                                   const domain::splat::RenderSettings& settings) {
  const std::optional<core::geometry::RasterizationInputFailure> failure =
      core::geometry::RasterizationInputValidator::Run(gaussians, camera, settings);
  if (failure.has_value()) {
    throw std::invalid_argument(core::io::RasterizationInputFailureTextConverter::Run(*failure));
  }
}

}  // namespace phase::infrastructure::splat
