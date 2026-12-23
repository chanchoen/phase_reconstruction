#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "test_support/cpu_reference/splat_pixel_alpha_calculator.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {
struct SplatForwardRasterizerWithSortingTest {
  static constexpr float kTolerance_ = 1e-6f;
};

static Eigen::Vector3f PixelColor(const domain::frame::RenderedImage& image, int x, int y) {
  return Eigen::Vector3f(image.red()(y, x), image.green()(y, x), image.blue()(y, x));
}

static domain::frame::PinholeCamera MakeSinglePixelCamera() {
  return test_support::MakeCamera(1, 1, 10.0f);
}

static float DrawnOpacity(const domain::frame::PinholeCamera& camera,
                          const Eigen::Vector3f& position, float scale, float opacity) {
  return opacity *
         EwaProjectionCalculator::Run(position, scale * scale * Eigen::Matrix3f::Identity(), camera)
             .opacity_compensation();
}

TEST(SplatForwardRasterizerWithSorting, EmptySetRendersBackground) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const domain::frame::RenderedImage image =
      *SplatForwardRasterizerWithSorting::Run(test_support::MakeEmptySet(3), camera, settings);
  ASSERT_EQ(image.red().rows(), 18);
  ASSERT_EQ(image.red().cols(), 24);
  EXPECT_TRUE((image.red().array() == settings.background_rgb().x()).all());
  EXPECT_TRUE((image.green().array() == settings.background_rgb().y()).all());
  EXPECT_TRUE((image.blue().array() == settings.background_rgb().z()).all());
  EXPECT_TRUE((image.alpha().array() == 0.0f).all());
}

TEST(SplatForwardRasterizerWithSorting, CenteredIsotropicGaussianIsSymmetricBlob) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 0.3f, 0.8f,
                               Eigen::Vector3f(0.9f, 0.6f, 0.1f));
  const domain::frame::RenderedImage image =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);

  for (int y = 0; y < 18; ++y) {
    for (int x = 0; x < 24; ++x) {
      EXPECT_NEAR(image.alpha()(y, x), image.alpha()(17 - y, x),
                  SplatForwardRasterizerWithSortingTest::kTolerance_);
      EXPECT_NEAR(image.alpha()(y, x), image.alpha()(y, 23 - x),
                  SplatForwardRasterizerWithSortingTest::kTolerance_);
      EXPECT_NEAR(image.red()(y, x), image.red()(17 - y, 23 - x),
                  SplatForwardRasterizerWithSortingTest::kTolerance_);
    }
  }
  const float peak = image.alpha()(8, 11);
  EXPECT_FLOAT_EQ(image.alpha().maxCoeff(), peak);
  EXPECT_GT(peak, 0.0f);
  EXPECT_LT(peak, 1.0f);
  EXPECT_GT(peak, image.alpha()(8, 9));
  EXPECT_GT(image.alpha()(8, 9), image.alpha()(8, 6));
}

TEST(SplatForwardRasterizerWithSorting, TwoGaussiansCompositeFrontToBackByDepth) {
  const domain::frame::PinholeCamera camera = MakeSinglePixelCamera();
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const Eigen::Vector3f front_color(0.9f, 0.1f, 0.1f);
  const Eigen::Vector3f back_color(0.1f, 0.2f, 0.9f);
  const float front_opacity = DrawnOpacity(camera, Eigen::Vector3f(0.0f, 0.0f, 2.0f), 0.5f, 0.7f);
  const float back_opacity = DrawnOpacity(camera, Eigen::Vector3f(0.0f, 0.0f, 4.0f), 0.5f, 0.6f);
  const Eigen::Vector3f expected =
      front_opacity * front_color + (1.0f - front_opacity) * back_opacity * back_color +
      (1.0f - front_opacity) * (1.0f - back_opacity) * settings.background_rgb();

  for (const auto& back_first : {false, true}) {
    domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
    if (back_first) {
      test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 4.0f), 0.5f, 0.6f,
                                   back_color);
    }
    test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 2.0f), 0.5f, 0.7f,
                                 front_color);
    if (!back_first) {
      test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 4.0f), 0.5f, 0.6f,
                                   back_color);
    }
    const domain::frame::RenderedImage image =
        *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);
    EXPECT_TRUE(PixelColor(image, 0, 0)
                    .isApprox(expected, SplatForwardRasterizerWithSortingTest::kTolerance_))
        << back_first;
    EXPECT_NEAR(image.alpha()(0, 0), 1.0f - (1.0f - front_opacity) * (1.0f - back_opacity),
                SplatForwardRasterizerWithSortingTest::kTolerance_);
    EXPECT_GT(image.red()(0, 0), image.blue()(0, 0));
  }
}

TEST(SplatForwardRasterizerWithSorting, OrdersByCameraDepthNotDistance) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 2.1f), 0.2f, 0.5f,
                               Eigen::Vector3f::Constant(0.5f));
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.8f, 0.0f, 2.0f), 0.2f, 0.5f,
                               Eigen::Vector3f::Constant(0.5f));
  domain::splat::RasterizationCache cache;
  SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  EXPECT_EQ(cache.depth_sorted_splats(), (std::vector<int>{1, 0}));
}

TEST(SplatForwardRasterizerWithSorting, IdenticalDepthsAreOrderedByGaussianIndex) {
  const domain::frame::PinholeCamera camera = MakeSinglePixelCamera();
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const Eigen::Vector3f first_color(1.0f, 0.0f, 0.0f);
  const Eigen::Vector3f second_color(0.0f, 1.0f, 0.0f);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 0.5f, 0.5f,
                               first_color);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 0.5f, 0.5f,
                               second_color);

  domain::splat::RasterizationCache cache;
  const domain::frame::RenderedImage image =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  EXPECT_EQ(cache.depth_sorted_splats(), (std::vector<int>{0, 1}));
  const float opacity = DrawnOpacity(camera, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 0.5f, 0.5f);
  const Eigen::Vector3f expected = opacity * first_color +
                                   (1.0f - opacity) * opacity * second_color +
                                   (1.0f - opacity) * (1.0f - opacity) * settings.background_rgb();
  EXPECT_TRUE(PixelColor(image, 0, 0)
                  .isApprox(expected, SplatForwardRasterizerWithSortingTest::kTolerance_));

  const domain::frame::RenderedImage repeated =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);
  EXPECT_TRUE(repeated.red() == image.red() && repeated.green() == image.green());
}

TEST(SplatForwardRasterizerWithSorting, UncoveredPixelIsExactlyBackground) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians,
                               Eigen::Vector3f(-10.5f / 26.0f * 3.0f, -7.5f / 26.0f * 3.0f, 3.0f),
                               0.1f, 0.99f, Eigen::Vector3f(1.0f, 1.0f, 1.0f));
  const domain::frame::RenderedImage image =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);
  EXPECT_GT(image.alpha()(1, 1), 0.5f);
  EXPECT_EQ(PixelColor(image, 20, 15), settings.background_rgb());
  EXPECT_EQ(image.alpha()(15, 20), 0.0f);
}

TEST(SplatForwardRasterizerWithSorting, PixelOutsideExtentRectangleGetsNoContribution) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(64, 48, 50.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 2.0f), 0.4f, 0.99f,
                               Eigen::Vector3f(1.0f, 1.0f, 1.0f));
  domain::splat::RasterizationCache cache;
  const domain::frame::RenderedImage image =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  const domain::splat::ProjectedSplat& splat = cache.projected_splats()[0];
  ASSERT_TRUE(splat.is_visible());
  const int outside_x = splat.extent().pixel_max().x();
  ASSERT_LT(outside_x, camera.width());
  const SplatPixelAlpha outside_alpha = SplatPixelAlphaCalculator::Run(
      splat, Eigen::Vector2f(static_cast<float>(outside_x) + 0.5f, 24.5f), settings);
  ASSERT_TRUE(outside_alpha.is_contributing);
  EXPECT_EQ(image.alpha()(24, outside_x), 0.0f);
  EXPECT_GT(image.alpha()(24, outside_x - 1), 0.0f);
}

TEST(SplatForwardRasterizerWithSorting, AlphaBelowMinimumIsSkipped) {
  const domain::frame::PinholeCamera camera = MakeSinglePixelCamera();
  domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const Eigen::Vector3f color(1.0f, 0.5f, 0.0f);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 0.5f, 0.003f, color);

  const domain::frame::RenderedImage skipped =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);
  EXPECT_EQ(PixelColor(skipped, 0, 0), settings.background_rgb());
  EXPECT_EQ(skipped.alpha()(0, 0), 0.0f);

  settings.set_min_alpha(0.0f);
  const domain::frame::RenderedImage kept =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);
  const float opacity = DrawnOpacity(camera, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 0.5f, 0.003f);
  EXPECT_TRUE(PixelColor(kept, 0, 0)
                  .isApprox(opacity * color + (1.0f - opacity) * settings.background_rgb(), 1e-5f));
  EXPECT_NEAR(kept.alpha()(0, 0), opacity, SplatForwardRasterizerWithSortingTest::kTolerance_);
}

TEST(SplatForwardRasterizerWithSorting, AlphaIsClampedToMaximum) {
  const domain::frame::PinholeCamera camera = MakeSinglePixelCamera();
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const Eigen::Vector3f color(0.2f, 0.9f, 0.4f);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 5.0f, 0.9999f, color);
  ASSERT_GT(DrawnOpacity(camera, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 5.0f, 0.9999f),
            settings.max_alpha());
  const domain::frame::RenderedImage image =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);
  EXPECT_NEAR(image.alpha()(0, 0), settings.max_alpha(),
              SplatForwardRasterizerWithSortingTest::kTolerance_);
  EXPECT_TRUE(PixelColor(image, 0, 0)
                  .isApprox(settings.max_alpha() * color +
                                (1.0f - settings.max_alpha()) * settings.background_rgb(),
                            SplatForwardRasterizerWithSortingTest::kTolerance_));
}

TEST(SplatForwardRasterizerWithSorting, StopsAfterTransmittanceDropsBelowEpsilon) {
  const domain::frame::PinholeCamera camera = MakeSinglePixelCamera();
  domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  for (int layer = 0; layer < 4; ++layer) {
    test_support::AppendGaussian(&gaussians,
                                 Eigen::Vector3f(0.0f, 0.0f, 1.0f + static_cast<float>(layer)),
                                 0.5f, 0.95f, Eigen::Vector3f(0.5f, 0.5f, 0.5f));
  }
  const domain::frame::RenderedImage four_layers =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);
  double transmittance = 1.0;
  for (int layer = 0; layer < 4; ++layer) {
    transmittance *=
        1.0 - DrawnOpacity(camera, Eigen::Vector3f(0.0f, 0.0f, 1.0f + static_cast<float>(layer)),
                           0.5f, 0.95f);
  }
  ASSERT_LT(transmittance, settings.transmittance_epsilon());
  EXPECT_NEAR(four_layers.alpha()(0, 0), 1.0 - transmittance, 1e-6);

  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 5.0f), 0.5f, 0.95f,
                               Eigen::Vector3f(1.0f, 0.0f, 0.0f));
  domain::splat::RasterizationCache cache;
  const domain::frame::RenderedImage five_layers =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  EXPECT_EQ(PixelColor(five_layers, 0, 0), PixelColor(four_layers, 0, 0));
  EXPECT_EQ(cache.pixel_list_offsets()[1] - cache.pixel_list_offsets()[0], 5);
  EXPECT_EQ(cache.processed_counts()[0], 4);

  settings.set_transmittance_epsilon(0.0f);
  const domain::frame::RenderedImage untruncated =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);
  EXPECT_GT(untruncated.red()(0, 0), five_layers.red()(0, 0));
}

TEST(SplatForwardRasterizerWithSorting, MipFilterLowersOpacityOfSubPixelGaussian) {
  const domain::frame::PinholeCamera camera = MakeSinglePixelCamera();
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 3.0f), 0.02f, 0.9f,
                               Eigen::Vector3f(1.0f, 1.0f, 1.0f));
  const domain::frame::RenderedImage mip = *SplatForwardRasterizerWithSorting::Run(
      gaussians, camera, test_support::MakeSettings(camera));
  EXPECT_GT(mip.alpha()(0, 0), 0.0f);
  EXPECT_LT(mip.alpha()(0, 0), 0.5f * 0.9f);
}

TEST(SplatForwardRasterizerWithSorting, CacheListsAreDepthOrderedAndConsistent) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(24, 18, 26.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const domain::splat::GaussianSet gaussians = test_support::GenerateRandomScene(camera, 12, 2, 7u);
  domain::splat::RasterizationCache cache;
  const domain::frame::RenderedImage image =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  ASSERT_EQ(cache.pixel_list_offsets().size(), static_cast<std::size_t>(24 * 18 + 1));
  for (int pixel = 0; pixel < 24 * 18; ++pixel) {
    const int begin = cache.pixel_list_offsets()[static_cast<std::size_t>(pixel)];
    const int end = cache.pixel_list_offsets()[static_cast<std::size_t>(pixel) + 1];
    EXPECT_LE(cache.processed_counts()[static_cast<std::size_t>(pixel)], end - begin);
    for (int entry = begin + 1; entry < end; ++entry) {
      const domain::splat::ProjectedSplat& previous =
          cache.projected_splats()[static_cast<std::size_t>(
              cache.pixel_list_splats()[static_cast<std::size_t>(entry - 1)])];
      const domain::splat::ProjectedSplat& current =
          cache.projected_splats()[static_cast<std::size_t>(
              cache.pixel_list_splats()[static_cast<std::size_t>(entry)])];
      EXPECT_LE(previous.depth(), current.depth());
    }
  }
  EXPECT_TRUE(image.alpha().isApprox(Eigen::MatrixXf::Ones(18, 24) - cache.final_transmittance(),
                                     SplatForwardRasterizerWithSortingTest::kTolerance_));
}

TEST(SplatForwardRasterizerWithSorting, RejectsMismatchedOrInvalidInputs) {
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(24, 18, 26.0f);
  domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(1);
  settings.set_image_width(23);
  EXPECT_EQ(SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings), nullptr);
  settings.set_image_width(24);
  settings.set_max_alpha(1.5f);
  EXPECT_EQ(SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings), nullptr);
  settings.set_max_alpha(0.99f);
  gaussians.sh_coefficients().resize(0, 5);
  EXPECT_EQ(SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings), nullptr);
}

}  // namespace phase::core::geometry
