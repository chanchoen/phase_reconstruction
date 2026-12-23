#include "core/geometry/splatting/surface_point_gaussian_set_generator.h"

#include <gtest/gtest.h>

#include <cmath>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

TEST(SurfacePointGaussianSetGenerator, MakesOneRoundOpaqueGaussianPerPoint) {
  Eigen::MatrixXf positions(2, 3);
  positions << 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f;
  SurfacePointGaussianSetGenerator::ColorMatrix colors(2, 3);
  colors << 255, 0, 255, 0, 255, 0;
  const domain::splat::GaussianSet gaussians =
      SurfacePointGaussianSetGenerator::Run(positions, colors, 0.02f);
  ASSERT_TRUE(gaussians.IsValid());
  ASSERT_EQ(gaussians.size(), 2);
  EXPECT_EQ(gaussians.positions(), positions);
  EXPECT_NEAR(gaussians.log_scales()(1, 2), std::log(0.02f), 1e-6f);
  EXPECT_EQ(gaussians.rotations()(0, 0), 1.0f);
  EXPECT_EQ(gaussians.rotations()(0, 1), 0.0f);
  EXPECT_GT(gaussians.logit_opacities()(0), 0.0f);
  EXPECT_GT(gaussians.sh_coefficients()(0, 0), 0.0f);
  EXPECT_LT(gaussians.sh_coefficients()(0, 1), 0.0f);
}

TEST(SurfacePointGaussianSetGenerator, LeavesTheColorGrayWithoutColorsAndIsEmptyWithoutASpacing) {
  const Eigen::MatrixXf positions = Eigen::MatrixXf::Zero(3, 3);
  const domain::splat::GaussianSet gray = SurfacePointGaussianSetGenerator::Run(
      positions, SurfacePointGaussianSetGenerator::ColorMatrix(), 0.01f);
  ASSERT_EQ(gray.size(), 3);
  EXPECT_EQ(gray.sh_coefficients().cwiseAbs().maxCoeff(), 0.0f);
  EXPECT_EQ(SurfacePointGaussianSetGenerator::Run(
                positions, SurfacePointGaussianSetGenerator::ColorMatrix(), 0.0f)
                .size(),
            0);
}

}  // namespace phase::core::geometry
