#include "core/io/label/rasterization_input_failure_text_converter.h"

namespace phase::core::io {

std::string RasterizationInputFailureTextConverter::Run(
    geometry::RasterizationInputFailure failure) {
  switch (failure) {
    case geometry::RasterizationInputFailure::kInconsistentGaussians:
      return "Gaussian set has inconsistent field shapes.";
    case geometry::RasterizationInputFailure::kInvalidCamera:
      return "Camera intrinsics are invalid.";
    case geometry::RasterizationInputFailure::kImageSizeMismatch:
      return "Render image size must match the camera image size.";
    case geometry::RasterizationInputFailure::kSettingsOutOfRange:
      return "Render settings are out of range.";
  }
  return "Render settings are out of range.";
}

}  // namespace phase::core::io
