#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_BACKWARD_RASTERIZER_WITH_SORTING_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_BACKWARD_RASTERIZER_WITH_SORTING_H_

#include <memory>
#include <vector>

#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "test_support/cpu_reference/splat_pixel_alpha_calculator.h"
#include "test_support/cpu_reference/splat_projection_gradient_calculator_with_ewa.h"

namespace phase::core::geometry {

class SplatBackwardRasterizerWithSorting {
 public:
  static std::shared_ptr<domain::splat::GaussianSetGradients> Run(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings, const domain::splat::RasterizationCache& cache,
      const domain::frame::RenderedImage& image_gradient);

  static std::shared_ptr<domain::splat::GaussianSetGradients> Run(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      const domain::frame::RenderedImage& image_gradient);

 private:
  struct PixelContribution {
    int splat_index = 0;
    SplatPixelAlpha pixel_alpha;
    float transmittance = 1.0f;
    Eigen::Vector3f through = Eigen::Vector3f::Zero();
  };

  static bool AreInputsValid(const domain::splat::GaussianSet& gaussians,
                             const domain::splat::RenderSettings& settings,
                             const domain::splat::RasterizationCache& cache,
                             const domain::frame::RenderedImage& image_gradient);

  static std::vector<SplatScreenGradient> CalculateScreenGradients(
      const domain::splat::RenderSettings& settings, const domain::splat::RasterizationCache& cache,
      const domain::frame::RenderedImage& image_gradient);

  static void AccumulatePixel(const Eigen::Vector3f& background,
                              const std::vector<domain::splat::ProjectedSplat>& projected_splats,
                              const std::vector<PixelContribution>& contributions,
                              const Eigen::Vector3f& color_gradient, float alpha_gradient,
                              const Eigen::Vector3f& final_color, float final_transmittance,
                              std::vector<SplatScreenGradient>* screen_gradients);
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_BACKWARD_RASTERIZER_WITH_SORTING_H_
