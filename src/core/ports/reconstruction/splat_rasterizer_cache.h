#ifndef CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_CACHE_H_
#define CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_CACHE_H_

namespace phase::core::ports {

class SplatRasterizerCache {
 public:
  virtual ~SplatRasterizerCache() = default;

 protected:
  SplatRasterizerCache() = default;
  SplatRasterizerCache(const SplatRasterizerCache&) = default;
  SplatRasterizerCache& operator=(const SplatRasterizerCache&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_CACHE_H_
