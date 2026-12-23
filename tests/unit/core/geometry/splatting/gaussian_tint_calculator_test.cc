#include "core/geometry/splatting/gaussian_tint_calculator.h"

#include <gtest/gtest.h>

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"

namespace phase::core::geometry {

static domain::splat::GaussianSet TwoGaussians() {
  domain::splat::GaussianSet set;
  set.set_sh_degree(1);
  set.positions() = Eigen::MatrixXf::Constant(2, 3, 0.5f);
  set.log_scales() = Eigen::MatrixXf::Constant(2, 3, -2.0f);
  set.rotations() = Eigen::MatrixXf::Zero(2, 4);
  set.rotations().col(0).setOnes();
  set.logit_opacities() = Eigen::VectorXf::Constant(2, 1.5f);
  set.sh_coefficients() = Eigen::MatrixXf::Constant(2, 12, 0.3f);
  const float white =
      0.5f / static_cast<float>(SphericalHarmonicsBasisCalculator::kDegreeZeroBasis_);
  set.sh_coefficients().row(0).head<3>().setConstant(white);
  set.sh_coefficients().row(1).head<3>().setConstant(-white);
  return set;
}

static Eigen::Vector3f DcColor(const domain::splat::GaussianSet& set, Eigen::Index row) {
  const float basis = static_cast<float>(SphericalHarmonicsBasisCalculator::kDegreeZeroBasis_);
  return Eigen::Vector3f::Constant(0.5f) +
         basis * set.sh_coefficients().row(row).head<3>().transpose();
}

TEST(GaussianTintCalculatorTest, EveryGaussianTakesTheTintAndKeepsItsBrightnessAsShade) {
  const Eigen::Vector3f sky(0.35f, 0.7f, 0.94f);
  const domain::splat::GaussianSet tinted = GaussianTintCalculator::Run(TwoGaussians(), sky);
  const Eigen::Vector3f bright = DcColor(tinted, 0);
  const Eigen::Vector3f dark = DcColor(tinted, 1);
  EXPECT_TRUE(bright.isApprox(sky, 1e-5f)) << "a white Gaussian takes the whole tint";
  EXPECT_TRUE(dark.isApprox(GaussianTintCalculator::kShadeFloor_ * sky, 1e-5f))
      << "a black one keeps the shade floor";
  EXPECT_NEAR(bright.normalized().dot(dark.normalized()), 1.0f, 1e-5f) << "one hue";
}

TEST(GaussianTintCalculatorTest, ViewDependentColourGoesAndShapeStays) {
  const domain::splat::GaussianSet source = TwoGaussians();
  const domain::splat::GaussianSet tinted =
      GaussianTintCalculator::Run(source, Eigen::Vector3f(0.35f, 0.7f, 0.94f));
  EXPECT_TRUE(tinted.sh_coefficients().rightCols(9).isZero());
  EXPECT_EQ(tinted.positions(), source.positions());
  EXPECT_EQ(tinted.log_scales(), source.log_scales());
  EXPECT_EQ(tinted.rotations(), source.rotations());
  EXPECT_EQ(tinted.logit_opacities(), source.logit_opacities());
  EXPECT_TRUE(tinted.IsValid());
}

}  // namespace phase::core::geometry
