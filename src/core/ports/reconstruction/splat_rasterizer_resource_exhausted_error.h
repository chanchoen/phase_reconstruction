#ifndef CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_RESOURCE_EXHAUSTED_ERROR_H_
#define CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_RESOURCE_EXHAUSTED_ERROR_H_

#include <cstddef>
#include <stdexcept>
#include <string>

namespace phase::core::ports {

class SplatRasterizerResourceExhaustedError : public std::runtime_error {
 public:
  SplatRasterizerResourceExhaustedError(const std::string& message, std::size_t required_bytes,
                                        std::size_t available_bytes);

  std::size_t required_bytes() const;
  std::size_t available_bytes() const;

 private:
  std::size_t required_bytes_;
  std::size_t available_bytes_;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_RESOURCE_EXHAUSTED_ERROR_H_
