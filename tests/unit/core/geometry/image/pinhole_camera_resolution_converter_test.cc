#include "core/geometry/image/pinhole_camera_resolution_converter.h"

#include <gtest/gtest.h>
#include <cmath>
#include <string>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/image/image_downsample_calculator_with_area_average.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

static domain::frame::PinholeCamera MakeOffCenterCamera() {
  domain::frame::PinholeCamera camera;
  camera.set_width(64);
  camera.set_height(48);
  camera.set_fx(50.0f);
  camera.set_fy(44.0f);
  camera.set_cx(31.25f);
  camera.set_cy(22.75f);
  camera.rotation_camera_from_world() =
      Eigen::AngleAxisf(0.3f, Eigen::Vector3f(0.2f, 1.0f, -0.1f).normalized()).toRotationMatrix();
  camera.translation_camera_from_world() = Eigen::Vector3f(0.1f, -0.2f, 0.3f);
  return camera;
}

static domain::splat::RenderSettings MakeRenderSettings(
    const domain::frame::PinholeCamera& camera) {
  domain::splat::RenderSettings settings;
  settings.set_image_width(camera.width());
  settings.set_image_height(camera.height());
  return settings;
}

static Eigen::Vector3f PointAt(const domain::frame::PinholeCamera& camera, float u, float v,
                               float z) {
  const Eigen::Vector3f point_camera((u - camera.cx()) / camera.fx() * z,
                                     (v - camera.cy()) / camera.fy() * z, z);
  return camera.rotation_camera_from_world().transpose() *
         (point_camera - camera.translation_camera_from_world());
}

static Eigen::Vector2d Centroid(const Eigen::MatrixXf& channel) {
  double sum = 0.0;
  Eigen::Vector2d moment = Eigen::Vector2d::Zero();
  for (Eigen::Index y = 0; y < channel.rows(); ++y) {
    for (Eigen::Index x = 0; x < channel.cols(); ++x) {
      const double value = channel(y, x);
      sum += value;
      moment += value * Eigen::Vector2d(static_cast<double>(x) + 0.5, static_cast<double>(y) + 0.5);
    }
  }
  return moment / sum;
}

TEST(PinholeCameraResolutionConverter, ScalesIntrinsicsAboutThePixelCorner) {
  const domain::frame::PinholeCamera camera = MakeOffCenterCamera();
  const domain::frame::PinholeCamera half =
      PinholeCameraResolutionConverter::Run(camera, 32, 24).value();
  EXPECT_EQ(half.width(), 32);
  EXPECT_EQ(half.height(), 24);
  EXPECT_FLOAT_EQ(half.fx(), 25.0f);
  EXPECT_FLOAT_EQ(half.fy(), 22.0f);
  EXPECT_FLOAT_EQ(half.cx(), 15.625f);
  EXPECT_FLOAT_EQ(half.cy(), 11.375f);
  EXPECT_EQ(half.rotation_camera_from_world(), camera.rotation_camera_from_world());
  EXPECT_EQ(half.translation_camera_from_world(), camera.translation_camera_from_world());

  const domain::frame::PinholeCamera uneven =
      PinholeCameraResolutionConverter::Run(camera, 40, 31).value();
  EXPECT_FLOAT_EQ(uneven.fx(), 50.0f * 40.0f / 64.0f);
  EXPECT_FLOAT_EQ(uneven.cx(), 31.25f * 40.0f / 64.0f);
  EXPECT_FLOAT_EQ(uneven.fy(), 44.0f * 31.0f / 48.0f);
  EXPECT_FLOAT_EQ(uneven.cy(), 22.75f * 31.0f / 48.0f);

  const domain::frame::PinholeCamera same =
      PinholeCameraResolutionConverter::Run(camera, 64, 48).value();
  EXPECT_EQ(same.fx(), camera.fx());
  EXPECT_EQ(same.cx(), camera.cx());
  EXPECT_EQ(same.cy(), camera.cy());
}

TEST(PinholeCameraResolutionConverter, FullResolutionPixelCentersMapToScaledPoints) {
  const domain::frame::PinholeCamera camera = MakeOffCenterCamera();
  const domain::frame::PinholeCamera half =
      PinholeCameraResolutionConverter::Run(camera, 32, 24).value();
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, PointAt(camera, 20.5f, 14.5f, 3.0f), 0.05f, 0.8f,
                               Eigen::Vector3f::Ones());

  domain::splat::RasterizationCache full_cache;
  geometry::SplatForwardRasterizerWithSorting::Run(gaussians, camera, MakeRenderSettings(camera),
                                                   &full_cache);
  domain::splat::RasterizationCache half_cache;
  geometry::SplatForwardRasterizerWithSorting::Run(gaussians, half, MakeRenderSettings(half),
                                                   &half_cache);
  ASSERT_TRUE(full_cache.projected_splats()[0].is_visible());
  ASSERT_TRUE(half_cache.projected_splats()[0].is_visible());
  EXPECT_NEAR(full_cache.projected_splats()[0].mean_pixel().x(), 20.5f, 1e-4f);
  EXPECT_NEAR(full_cache.projected_splats()[0].mean_pixel().y(), 14.5f, 1e-4f);
  EXPECT_NEAR(half_cache.projected_splats()[0].mean_pixel().x(), 10.25f, 1e-4f);
  EXPECT_NEAR(half_cache.projected_splats()[0].mean_pixel().y(), 7.25f, 1e-4f);
}

TEST(PinholeCameraResolutionConverter, RenderMatchesTheAreaDownsampledFullResolutionRender) {
  const domain::frame::PinholeCamera camera = MakeOffCenterCamera();
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, PointAt(camera, 27.3f, 19.6f, 3.0f), 0.2f, 0.6f,
                               Eigen::Vector3f::Ones());
  const domain::frame::RenderedImage full = *geometry::SplatForwardRasterizerWithSorting::Run(
      gaussians, camera, MakeRenderSettings(camera));
  const Eigen::Vector2d downsampled_centroid =
      Centroid(*geometry::ImageDownsampleCalculatorWithAreaAverage::Run(full.red(), 32));
  EXPECT_NEAR(downsampled_centroid.x(), 0.5 * Centroid(full.red()).x(), 1e-4);

  const domain::frame::PinholeCamera half =
      PinholeCameraResolutionConverter::Run(camera, 32, 24).value();
  const Eigen::Vector2d half_centroid = Centroid(
      geometry::SplatForwardRasterizerWithSorting::Run(gaussians, half, MakeRenderSettings(half))
          ->red());
  domain::frame::PinholeCamera center_origin = half;
  center_origin.set_cx((camera.cx() + 0.5f) * 0.5f - 0.5f);
  center_origin.set_cy((camera.cy() + 0.5f) * 0.5f - 0.5f);
  const Eigen::Vector2d center_origin_centroid =
      Centroid(geometry::SplatForwardRasterizerWithSorting::Run(gaussians, center_origin,
                                                                MakeRenderSettings(center_origin))
                   ->red());

  const double error = (half_centroid - downsampled_centroid).norm();
  const double center_origin_error = (center_origin_centroid - downsampled_centroid).norm();
  RecordProperty("centroid_error_px", std::to_string(error));
  RecordProperty("center_origin_centroid_error_px", std::to_string(center_origin_error));
  EXPECT_LT(error, 0.03);
  EXPECT_GT(center_origin_error, 0.3);
}

TEST(PinholeCameraResolutionConverter, RejectsInvalidCamerasAndSizes) {
  const domain::frame::PinholeCamera camera = MakeOffCenterCamera();
  EXPECT_FALSE(PinholeCameraResolutionConverter::Run(camera, 0, 24).has_value());
  EXPECT_FALSE(PinholeCameraResolutionConverter::Run(camera, 32, -1).has_value());
  domain::frame::PinholeCamera invalid = camera;
  invalid.set_fx(0.0f);
  EXPECT_FALSE(PinholeCameraResolutionConverter::Run(invalid, 32, 24).has_value());
}

}  // namespace phase::core::geometry
