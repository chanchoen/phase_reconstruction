#ifndef CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_H_
#define CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_H_

#include <memory>
#include <optional>
#include <string>

#include "core/ports/reconstruction/splat_rasterizer_cache.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"

namespace phase::core::ports {

class SplatRasterizerForwardResult {
 public:
  const domain::frame::RenderedImage& image() const;
  domain::frame::RenderedImage& image();
  void set_image(const domain::frame::RenderedImage& image);
  const std::shared_ptr<const SplatRasterizerCache>& cache() const;
  void set_cache(std::shared_ptr<const SplatRasterizerCache> cache);

 private:
  domain::frame::RenderedImage image_;
  std::shared_ptr<const SplatRasterizerCache> cache_;
};

class SplatRasterizer {
 public:
  virtual ~SplatRasterizer() = default;

  virtual std::string backend_name() const = 0;

  virtual std::optional<SplatRasterizerForwardResult> Forward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) = 0;
  virtual std::optional<SplatRasterizerForwardResult> ForwardGiven(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) = 0;

 protected:
  SplatRasterizer() = default;
  SplatRasterizer(const SplatRasterizer&) = default;
  SplatRasterizer& operator=(const SplatRasterizer&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_SPLAT_RASTERIZER_H_
