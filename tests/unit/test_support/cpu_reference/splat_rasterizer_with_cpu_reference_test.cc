#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"

#include <gtest/gtest.h>
#include <cstddef>
#include <cstring>
#include <memory>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "core/ports/reconstruction/splat_rasterizer.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "test_support/cpu_reference/splat_backward_rasterizer_with_sorting.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/rasterization_test_support.h"

namespace phase::infrastructure::rendering {

static bool IsBitIdentical(const Eigen::MatrixXf& left, const Eigen::MatrixXf& right) {
  return left.rows() == right.rows() && left.cols() == right.cols() &&
         std::memcmp(left.data(), right.data(),
                     static_cast<std::size_t>(left.size()) * sizeof(float)) == 0;
}

static void ExpectBitIdentical(const domain::frame::RenderedImage& left,
                               const domain::frame::RenderedImage& right) {
  EXPECT_TRUE(IsBitIdentical(left.red(), right.red()));
  EXPECT_TRUE(IsBitIdentical(left.green(), right.green()));
  EXPECT_TRUE(IsBitIdentical(left.blue(), right.blue()));
  EXPECT_TRUE(IsBitIdentical(left.alpha(), right.alpha()));
}

static void ExpectBitIdentical(const domain::splat::GaussianSetGradients& left,
                               const domain::splat::GaussianSetGradients& right) {
  EXPECT_TRUE(IsBitIdentical(left.positions(), right.positions()));
  EXPECT_TRUE(IsBitIdentical(left.log_scales(), right.log_scales()));
  EXPECT_TRUE(IsBitIdentical(left.rotations(), right.rotations()));
  EXPECT_TRUE(IsBitIdentical(left.logit_opacities(), right.logit_opacities()));
  EXPECT_TRUE(IsBitIdentical(left.sh_coefficients(), right.sh_coefficients()));
  EXPECT_TRUE(IsBitIdentical(left.mean_pixels(), right.mean_pixels()));
  EXPECT_TRUE(left.camera_pose() == right.camera_pose());
}

class ForeignCache final : public core::ports::SplatRasterizerCache {};

TEST(SplatRasterizerWithCpuReferenceTest, MatchesDirectReferenceCallsBitForBit) {
  const domain::frame::PinholeCamera camera =
      core::geometry::test_support::MakeTiltedCamera(40, 30, 36.0f);
  domain::splat::GaussianSet gaussians =
      core::geometry::test_support::GenerateRandomScene(camera, 24, 2, 17u);
  core::geometry::test_support::AppendOffFrustumGaussian(&gaussians, camera);
  const domain::splat::RenderSettings settings = core::geometry::test_support::MakeSettings(camera);
  const domain::frame::RenderedImage image_gradient =
      core::geometry::test_support::MakeRandomImage(40, 30, true, 5u);

  domain::splat::RasterizationCache direct_cache;
  const domain::frame::RenderedImage direct_image =
      *core::geometry::SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings,
                                                              &direct_cache);
  const domain::splat::GaussianSetGradients direct_gradients =
      *core::geometry::SplatBackwardRasterizerWithSorting::Run(gaussians, camera, settings,
                                                               direct_cache, image_gradient);

  SplatRasterizerWithCpuReference rasterizer;
  EXPECT_EQ(rasterizer.backend_name(), "cpu");
  const core::ports::SplatRasterizerForwardResult forward =
      *rasterizer.Forward(gaussians, camera, settings);
  ASSERT_NE(forward.cache(), nullptr);
  ExpectBitIdentical(forward.image(), direct_image);
  ExpectBitIdentical(
      *rasterizer.Backward(gaussians, camera, settings, forward.cache(), image_gradient),
      direct_gradients);
  ExpectBitIdentical(*rasterizer.Backward(gaussians, camera, settings, nullptr, image_gradient),
                     direct_gradients);
  EXPECT_GT(direct_gradients.positions().cwiseAbs().maxCoeff(), 0.0f);
}

TEST(SplatRasterizerWithCpuReference, RejectsForeignCachesAndInvalidInputs) {
  const domain::frame::PinholeCamera camera =
      core::geometry::test_support::MakeCamera(16, 12, 14.0f);
  const domain::splat::GaussianSet gaussians =
      core::geometry::test_support::GenerateRandomScene(camera, 5, 0, 3u);
  const domain::splat::RenderSettings settings = core::geometry::test_support::MakeSettings(camera);
  const domain::frame::RenderedImage image_gradient =
      core::geometry::test_support::MakeRandomImage(16, 12, false, 9u);
  SplatRasterizerWithCpuReference rasterizer;

  EXPECT_FALSE(
      rasterizer
          .Backward(gaussians, camera, settings, std::make_shared<ForeignCache>(), image_gradient)
          .has_value());
  domain::splat::RenderSettings wrong_size = settings;
  wrong_size.set_image_width(17);
  EXPECT_FALSE(rasterizer.Forward(gaussians, camera, wrong_size).has_value());
  EXPECT_FALSE(rasterizer
                   .Backward(gaussians, camera, settings, nullptr,
                             core::geometry::test_support::MakeRandomImage(15, 12, false, 9u))
                   .has_value());
}

}  // namespace phase::infrastructure::rendering
