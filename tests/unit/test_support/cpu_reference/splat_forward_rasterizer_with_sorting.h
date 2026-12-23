#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_FORWARD_RASTERIZER_WITH_SORTING_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_FORWARD_RASTERIZER_WITH_SORTING_H_

#include <memory>
#include <vector>

#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"

namespace phase::core::geometry {

class SplatForwardRasterizerWithSorting {
 public:
  static std::shared_ptr<domain::frame::RenderedImage> Run(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings);

  static std::shared_ptr<domain::frame::RenderedImage> Run(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings, domain::splat::RasterizationCache* cache);

 private:
  static void BinSplatsToPixels(domain::splat::RasterizationCache* cache);
  static domain::frame::RenderedImage Composite(const domain::splat::RenderSettings& settings,
                                                domain::splat::RasterizationCache* cache);
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_FORWARD_RASTERIZER_WITH_SORTING_H_
