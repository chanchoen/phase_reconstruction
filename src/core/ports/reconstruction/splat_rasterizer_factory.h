#ifndef CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_FACTORY_H_
#define CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_FACTORY_H_

#include <memory>

#include "core/ports/reconstruction/splat_rasterizer_backend.h"

namespace phase::core::ports {

class SplatRasterizerFactory {
 public:
  virtual ~SplatRasterizerFactory() = default;

  virtual std::shared_ptr<SplatRasterizerBackend> Create() = 0;

 protected:
  SplatRasterizerFactory() = default;
  SplatRasterizerFactory(const SplatRasterizerFactory&) = default;
  SplatRasterizerFactory& operator=(const SplatRasterizerFactory&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_FACTORY_H_
