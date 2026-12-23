#include "phase/reconstructed_gaussian_splats.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

namespace phase {

TEST(ReconstructedGaussianSplatsTest, KeepsTheValuesOfItsGaussians) {
  const ReconstructedGaussianSplats splats(
      0, std::vector<float>(6, 1.0f), std::vector<float>(6, 2.0f), std::vector<float>(8, 3.0f),
      std::vector<float>(2, 4.0f), std::vector<float>(6, 5.0f));
  EXPECT_EQ(splats.size(), 2u);
  EXPECT_EQ(splats.sh_degree(), 0);
  EXPECT_EQ(splats.positions(), std::vector<float>(6, 1.0f));
  EXPECT_EQ(splats.log_scales(), std::vector<float>(6, 2.0f));
  EXPECT_EQ(splats.rotations(), std::vector<float>(8, 3.0f));
  EXPECT_EQ(splats.logit_opacities(), std::vector<float>(2, 4.0f));
  EXPECT_EQ(splats.sh_coefficients(), std::vector<float>(6, 5.0f));
}

TEST(ReconstructedGaussianSplatsTest, CountsTheHarmonicsOfItsDegree) {
  const ReconstructedGaussianSplats splats(3, std::vector<float>(3), std::vector<float>(3),
                                           std::vector<float>(4), std::vector<float>(1),
                                           std::vector<float>(48));
  EXPECT_EQ(splats.size(), 1u);
  EXPECT_THROW(ReconstructedGaussianSplats(3, std::vector<float>(3), std::vector<float>(3),
                                           std::vector<float>(4), std::vector<float>(1),
                                           std::vector<float>(3)),
               std::invalid_argument);
}

TEST(ReconstructedGaussianSplatsTest, RejectsValuesThatDoNotFormGaussians) {
  EXPECT_THROW(ReconstructedGaussianSplats(0, std::vector<float>(5), std::vector<float>(6),
                                           std::vector<float>(8), std::vector<float>(2),
                                           std::vector<float>(6)),
               std::invalid_argument);
  EXPECT_THROW(
      ReconstructedGaussianSplats(4, std::vector<float>(), std::vector<float>(),
                                  std::vector<float>(), std::vector<float>(), std::vector<float>()),
      std::invalid_argument);
}

}  // namespace phase
