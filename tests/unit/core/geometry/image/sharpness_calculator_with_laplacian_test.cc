#include "core/geometry/image/sharpness_calculator_with_laplacian.h"

#include <gtest/gtest.h>

#include <limits>

#include "test_support/keyframe_selection_test_support.h"

namespace phase::core::geometry {

using test_support::BoxBlur;
using test_support::MakeCheckerboard;

TEST(SharpnessCalculatorWithLaplacianTest, ImpulseMatchesHandComputedVariance) {
  Eigen::MatrixXf image = Eigen::MatrixXf::Zero(5, 5);
  image(2, 2) = 1.0f;
  EXPECT_NEAR(SharpnessCalculatorWithLaplacian::Run(image).value(), 20.0f / 9.0f, 1e-6f);
}

TEST(SharpnessCalculatorWithLaplacianTest, FlatAndLinearImagesHaveZeroSharpness) {
  EXPECT_EQ(SharpnessCalculatorWithLaplacian::Run(Eigen::MatrixXf::Constant(40, 30, 0.37f)), 0.0f);
  Eigen::MatrixXf ramp(32, 48);
  for (Eigen::Index row = 0; row < ramp.rows(); ++row) {
    for (Eigen::Index column = 0; column < ramp.cols(); ++column) {
      ramp(row, column) = 0.01f * static_cast<float>(column) + 0.005f * static_cast<float>(row);
    }
  }
  EXPECT_NEAR(SharpnessCalculatorWithLaplacian::Run(ramp).value(), 0.0f, 1e-10f);
}

TEST(SharpnessCalculatorWithLaplacianTest, SharpCheckerboardBeatsBlurredVersions) {
  const Eigen::MatrixXf sharp = MakeCheckerboard(96, 128, 8);
  const float sharp_value = SharpnessCalculatorWithLaplacian::Run(sharp).value();
  const float light_blur = SharpnessCalculatorWithLaplacian::Run(BoxBlur(sharp, 1, 1)).value();
  const float heavy_blur = SharpnessCalculatorWithLaplacian::Run(BoxBlur(sharp, 2, 3)).value();
  EXPECT_GT(sharp_value, 0.0f);
  EXPECT_GT(sharp_value, 2.0f * light_blur);
  EXPECT_GT(light_blur, 2.0f * heavy_blur);
  EXPECT_GT(heavy_blur, 0.0f);
}

TEST(SharpnessCalculatorWithLaplacianTest, InvertedImageHasEqualSharpness) {
  const Eigen::MatrixXf image = MakeCheckerboard(32, 32, 4);
  const Eigen::MatrixXf inverted = Eigen::MatrixXf::Ones(32, 32) - image;
  EXPECT_FLOAT_EQ(SharpnessCalculatorWithLaplacian::Run(image).value(),
                  SharpnessCalculatorWithLaplacian::Run(inverted).value());
}

TEST(SharpnessCalculatorWithLaplacianTest, IsDeterministic) {
  const Eigen::MatrixXf image = BoxBlur(MakeCheckerboard(61, 77, 5, 3), 1, 2);
  const float first = SharpnessCalculatorWithLaplacian::Run(image).value();
  for (int repeat = 0; repeat < 3; ++repeat) {
    EXPECT_EQ(SharpnessCalculatorWithLaplacian::Run(image), first);
  }
}

TEST(SharpnessCalculatorWithLaplacianTest, ImagesWithoutInteriorReturnZero) {
  EXPECT_EQ(SharpnessCalculatorWithLaplacian::Run(Eigen::MatrixXf()), 0.0f);
  EXPECT_EQ(SharpnessCalculatorWithLaplacian::Run(Eigen::MatrixXf::Random(2, 50)), 0.0f);
  EXPECT_EQ(SharpnessCalculatorWithLaplacian::Run(Eigen::MatrixXf::Random(50, 2)), 0.0f);
}

TEST(SharpnessCalculatorWithLaplacianTest, RejectsNonFiniteValues) {
  Eigen::MatrixXf image = Eigen::MatrixXf::Zero(4, 4);
  image(1, 2) = std::numeric_limits<float>::quiet_NaN();
  EXPECT_FALSE(SharpnessCalculatorWithLaplacian::Run(image).has_value());
}

}  // namespace phase::core::geometry
