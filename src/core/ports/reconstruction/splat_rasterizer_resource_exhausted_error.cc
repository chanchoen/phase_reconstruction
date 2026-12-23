#include "core/ports/reconstruction/splat_rasterizer_resource_exhausted_error.h"

namespace phase::core::ports {

SplatRasterizerResourceExhaustedError::SplatRasterizerResourceExhaustedError(
    const std::string& message, std::size_t required_bytes, std::size_t available_bytes)
    : std::runtime_error(message),
      required_bytes_(required_bytes),
      available_bytes_(available_bytes) {}

std::size_t SplatRasterizerResourceExhaustedError::required_bytes() const {
  return required_bytes_;
}

std::size_t SplatRasterizerResourceExhaustedError::available_bytes() const {
  return available_bytes_;
}

}  // namespace phase::core::ports
