#include "apps/library/reconstructed_gaussian_splats_converter.h"

#include <gtest/gtest.h>

#include <memory>
#include <vector>

namespace phase::apps::library {

TEST(ReconstructedGaussianSplatsConverterTest, WritesTheValuesOfEachGaussianTogether) {
  domain::splat::GaussianSet gaussians;
  gaussians.set_sh_degree(0);
  gaussians.positions().resize(2, 3);
  gaussians.positions() << 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f;
  gaussians.log_scales().setConstant(2, 3, -1.0f);
  gaussians.rotations().resize(2, 4);
  gaussians.rotations() << 1.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f;
  gaussians.logit_opacities().resize(2);
  gaussians.logit_opacities() << 0.25f, 0.75f;
  gaussians.sh_coefficients().resize(2, 3);
  gaussians.sh_coefficients() << 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f;

  const std::shared_ptr<const ReconstructedGaussianSplats> splats =
      ReconstructedGaussianSplatsConverter::Run(gaussians);
  ASSERT_NE(splats, nullptr);
  EXPECT_EQ(splats->size(), 2u);
  EXPECT_EQ(splats->sh_degree(), 0);
  EXPECT_EQ(splats->positions(), (std::vector<float>{1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f}));
  EXPECT_EQ(splats->rotations(),
            (std::vector<float>{1.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f}));
  EXPECT_EQ(splats->logit_opacities(), (std::vector<float>{0.25f, 0.75f}));
  EXPECT_EQ(splats->sh_coefficients(), (std::vector<float>{0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f}));
  EXPECT_EQ(splats->log_scales(), std::vector<float>(6, -1.0f));
}

}  // namespace phase::apps::library
