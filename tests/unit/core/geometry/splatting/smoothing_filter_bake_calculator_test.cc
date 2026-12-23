#include "core/geometry/splatting/smoothing_filter_bake_calculator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

static domain::splat::GaussianSet MakeSet() {
  domain::splat::GaussianSet gaussians;
  gaussians.set_sh_degree(0);
  gaussians.positions() = Eigen::MatrixXf::Zero(3, 3);
  gaussians.log_scales().resize(3, 3);
  gaussians.log_scales() << std::log(0.01f), std::log(0.2f), std::log(0.05f), std::log(1.0f),
      std::log(1.0f), std::log(1.0f), std::log(0.003f), std::log(0.004f), std::log(0.5f);
  gaussians.rotations() = Eigen::MatrixXf::Zero(3, 4);
  gaussians.rotations().col(0).setOnes();
  gaussians.logit_opacities().resize(3);
  gaussians.logit_opacities() << 2.0f, -1.0f, 9.0f;
  gaussians.sh_coefficients() = Eigen::MatrixXf::Zero(3, 3);
  return gaussians;
}

static float Sigmoid(float logit) {
  return 1.0f / (1.0f + std::exp(-logit));
}

TEST(SmoothingFilterBakeCalculatorTest, WidensEveryAxisAndKeepsTheOpacityIntegral) {
  const domain::splat::GaussianSet original = MakeSet();
  domain::splat::GaussianSet baked = original;
  const std::vector<float> variances = {1e-4f, 0.0f, 2.5e-5f};
  SmoothingFilterBakeCalculator::Run(variances, &baked);
  const Eigen::MatrixXf& original_log_scales = original.log_scales();
  const Eigen::MatrixXf& baked_log_scales = baked.log_scales();
  const Eigen::VectorXf& original_logit_opacities = original.logit_opacities();
  const Eigen::VectorXf& baked_logit_opacities = baked.logit_opacities();
  for (const Eigen::Index row : {Eigen::Index{0}, Eigen::Index{2}}) {
    const float variance = variances[static_cast<std::size_t>(row)];
    float compensation = 1.0f;
    for (Eigen::Index axis = 0; axis < 3; ++axis) {
      const float scale = std::exp(original_log_scales(row, axis));
      const float filtered = std::sqrt(scale * scale + variance);
      EXPECT_NEAR(std::exp(baked_log_scales(row, axis)), filtered, 1e-6f * filtered);
      compensation *= scale / filtered;
    }
    const float expected = Sigmoid(original_logit_opacities(row)) * compensation;
    EXPECT_NEAR(Sigmoid(baked_logit_opacities(row)), expected, 1e-6f) << row;
    EXPECT_LT(Sigmoid(baked_logit_opacities(row)), Sigmoid(original_logit_opacities(row)));
  }
  EXPECT_EQ(baked.positions(), original.positions());
  EXPECT_EQ(baked.rotations(), original.rotations());
}

TEST(SmoothingFilterBakeCalculatorTest, RowsWithoutAFilterStayBitIdentical) {
  const domain::splat::GaussianSet original = MakeSet();
  domain::splat::GaussianSet baked = original;
  SmoothingFilterBakeCalculator::Run(std::vector<float>{0.0f, 0.0f, 0.0f}, &baked);
  EXPECT_EQ(std::memcmp(baked.log_scales().data(), original.log_scales().data(),
                        sizeof(float) * static_cast<std::size_t>(original.log_scales().size())),
            0);
  EXPECT_EQ(std::memcmp(baked.logit_opacities().data(), original.logit_opacities().data(),
                        sizeof(float) * static_cast<std::size_t>(original.size())),
            0);
}

TEST(SmoothingFilterBakeCalculatorTest, NeedsOneVariancePerGaussian) {
  domain::splat::GaussianSet gaussians = MakeSet();
  EXPECT_THROW(SmoothingFilterBakeCalculator::Run(std::vector<float>{0.0f}, &gaussians),
               std::invalid_argument);
  EXPECT_THROW(SmoothingFilterBakeCalculator::Run(std::vector<float>{0.0f, 0.0f, 0.0f}, nullptr),
               std::invalid_argument);
}

}  // namespace phase::core::geometry
