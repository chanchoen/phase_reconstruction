#include "core/ports/reconstruction/splat_rasterizer.h"

#include <utility>

namespace phase::core::ports {

const domain::frame::RenderedImage& SplatRasterizerForwardResult::image() const {
  return image_;
}

domain::frame::RenderedImage& SplatRasterizerForwardResult::image() {
  return image_;
}

void SplatRasterizerForwardResult::set_image(const domain::frame::RenderedImage& image) {
  image_ = image;
}

const std::shared_ptr<const SplatRasterizerCache>& SplatRasterizerForwardResult::cache() const {
  return cache_;
}

void SplatRasterizerForwardResult::set_cache(std::shared_ptr<const SplatRasterizerCache> cache) {
  cache_ = std::move(cache);
}

}  // namespace phase::core::ports
