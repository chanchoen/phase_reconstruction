#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/geometry/splatting/rasterization_input_validator.h"
#include "test_support/cpu_reference/splat_pixel_alpha_calculator.h"
#include "test_support/cpu_reference/splat_pixel_list_calculator.h"
#include "test_support/cpu_reference/splat_projection_calculator_with_ewa.h"

namespace phase::core::geometry {

std::shared_ptr<domain::frame::RenderedImage> SplatForwardRasterizerWithSorting::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) {
  domain::splat::RasterizationCache cache;
  return Run(gaussians, camera, settings, &cache);
}

std::shared_ptr<domain::frame::RenderedImage> SplatForwardRasterizerWithSorting::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings, domain::splat::RasterizationCache* cache) {
  if (cache == nullptr) {
    return nullptr;
  }
  if (RasterizationInputValidator::Run(gaussians, camera, settings).has_value()) {
    return nullptr;
  }
  *cache = domain::splat::RasterizationCache{};
  cache->set_image_width(settings.image_width());
  cache->set_image_height(settings.image_height());
  cache->projected_splats() = SplatProjectionCalculatorWithEwa::Run(gaussians, camera, settings);
  BinSplatsToPixels(cache);
  return std::make_shared<domain::frame::RenderedImage>(Composite(settings, cache));
}

void SplatForwardRasterizerWithSorting::BinSplatsToPixels(
    domain::splat::RasterizationCache* cache) {
  SplatPixelLists lists = SplatPixelListCalculator::Run(
      cache->projected_splats(), cache->image_width(), cache->image_height());
  cache->depth_sorted_splats() = std::move(lists.depth_sorted);
  cache->pixel_list_offsets() = std::move(lists.offsets);
  cache->pixel_list_splats() = std::move(lists.splats);
}

domain::frame::RenderedImage SplatForwardRasterizerWithSorting::Composite(
    const domain::splat::RenderSettings& settings, domain::splat::RasterizationCache* cache) {
  const int width = cache->image_width();
  const int height = cache->image_height();
  domain::frame::RenderedImage image;
  Eigen::MatrixXf& red = image.red();
  Eigen::MatrixXf& green = image.green();
  Eigen::MatrixXf& blue = image.blue();
  Eigen::MatrixXf& alpha = image.alpha();
  red.resize(height, width);
  green.resize(height, width);
  blue.resize(height, width);
  alpha.resize(height, width);
  Eigen::MatrixXf& final_transmittance = cache->final_transmittance();
  std::vector<int>& processed_counts = cache->processed_counts();
  final_transmittance.resize(height, width);
  processed_counts.assign(static_cast<std::size_t>(width) * height, 0);
  const std::vector<int>& pixel_list_offsets = cache->pixel_list_offsets();
  const std::vector<int>& pixel_list_splats = cache->pixel_list_splats();
  const std::vector<domain::splat::ProjectedSplat>& projected_splats = cache->projected_splats();
  const float transmittance_epsilon = settings.transmittance_epsilon();
  const Eigen::Vector3f& background_rgb = settings.background_rgb();

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const std::size_t pixel = static_cast<std::size_t>(y) * width + x;
      const Eigen::Vector2f pixel_center(static_cast<float>(x) + 0.5f,
                                         static_cast<float>(y) + 0.5f);
      const int list_begin = pixel_list_offsets[pixel];
      const int list_end = pixel_list_offsets[pixel + 1];
      Eigen::Vector3f color = Eigen::Vector3f::Zero();
      float transmittance = 1.0f;
      int processed = 0;
      for (int entry = list_begin; entry < list_end; ++entry) {
        ++processed;
        const domain::splat::ProjectedSplat& splat =
            projected_splats[static_cast<std::size_t>(pixel_list_splats[entry])];
        const SplatPixelAlpha pixel_alpha =
            SplatPixelAlphaCalculator::Run(splat, pixel_center, settings);
        if (!pixel_alpha.is_contributing) {
          continue;
        }
        color += (transmittance * pixel_alpha.alpha) * splat.color();
        transmittance *= 1.0f - pixel_alpha.alpha;
        if (transmittance < transmittance_epsilon) {
          break;
        }
      }
      color += transmittance * background_rgb;
      processed_counts[pixel] = processed;
      final_transmittance(y, x) = transmittance;
      red(y, x) = color.x();
      green(y, x) = color.y();
      blue(y, x) = color.z();
      alpha(y, x) = 1.0f - transmittance;
    }
  }
  return image;
}

}  // namespace phase::core::geometry
