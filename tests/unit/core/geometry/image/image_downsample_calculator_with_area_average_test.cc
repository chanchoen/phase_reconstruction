#include "core/geometry/image/image_downsample_calculator_with_area_average.h"

#include <gtest/gtest.h>

namespace phase::core::geometry {

TEST(ImageDownsampleCalculatorWithAreaAverageTest, IntegerFactorGivesBlockMeans) {
  Eigen::MatrixXf image(4, 4);
  image << 1, 3, 0, 0, 5, 7, 0, 4, 2, 2, 8, 8, 2, 2, 8, 8;
  const Eigen::MatrixXf result = *ImageDownsampleCalculatorWithAreaAverage::Run(image, 2);
  ASSERT_EQ(result.rows(), 2);
  ASSERT_EQ(result.cols(), 2);
  EXPECT_FLOAT_EQ(result(0, 0), 4.0f);
  EXPECT_FLOAT_EQ(result(0, 1), 1.0f);
  EXPECT_FLOAT_EQ(result(1, 0), 2.0f);
  EXPECT_FLOAT_EQ(result(1, 1), 8.0f);
}

TEST(ImageDownsampleCalculatorWithAreaAverageTest, FractionalFactorWeighsPartialCoverage) {
  Eigen::MatrixXf image(1, 3);
  image << 3.0f, 6.0f, 9.0f;
  const Eigen::MatrixXf result = *ImageDownsampleCalculatorWithAreaAverage::Run(image, 2);
  ASSERT_EQ(result.rows(), 1);
  ASSERT_EQ(result.cols(), 2);
  EXPECT_NEAR(result(0, 0), (3.0f * 1.0f + 6.0f * 0.5f) / 1.5f, 1e-6f);
  EXPECT_NEAR(result(0, 1), (6.0f * 0.5f + 9.0f * 1.0f) / 1.5f, 1e-6f);
}

TEST(ImageDownsampleCalculatorWithAreaAverageTest, KeepsAspectAndLongSide) {
  const Eigen::MatrixXf landscape = Eigen::MatrixXf::Constant(1080, 1920, 0.25f);
  const Eigen::MatrixXf small = *ImageDownsampleCalculatorWithAreaAverage::Run(landscape, 160);
  EXPECT_EQ(small.rows(), 90);
  EXPECT_EQ(small.cols(), 160);
  EXPECT_NEAR(small.minCoeff(), 0.25f, 1e-6f);
  EXPECT_NEAR(small.maxCoeff(), 0.25f, 1e-6f);

  const Eigen::MatrixXf portrait = Eigen::MatrixXf::Constant(301, 7, 1.0f);
  const Eigen::MatrixXf thin = *ImageDownsampleCalculatorWithAreaAverage::Run(portrait, 100);
  EXPECT_EQ(thin.rows(), 100);
  EXPECT_EQ(thin.cols(), 2);
  EXPECT_NEAR(thin.minCoeff(), 1.0f, 1e-5f);
  EXPECT_NEAR(thin.maxCoeff(), 1.0f, 1e-5f);
}

TEST(ImageDownsampleCalculatorWithAreaAverageTest, PreservesMeanForFractionalFactors) {
  const Eigen::MatrixXf image = Eigen::MatrixXf::Random(70, 110);
  const Eigen::MatrixXf result = *ImageDownsampleCalculatorWithAreaAverage::Run(image, 33);
  EXPECT_EQ(result.cols(), 33);
  EXPECT_EQ(result.rows(), 21);
  EXPECT_NEAR(result.mean(), image.mean(), 1e-4f);
}

TEST(ImageDownsampleCalculatorWithAreaAverageTest, NeverUpsamples) {
  const Eigen::MatrixXf image = Eigen::MatrixXf::Random(12, 9);
  const Eigen::MatrixXf result = *ImageDownsampleCalculatorWithAreaAverage::Run(image, 12);
  EXPECT_EQ(result, image);
  EXPECT_EQ(*ImageDownsampleCalculatorWithAreaAverage::Run(image, 500), image);
}

TEST(ImageDownsampleCalculatorWithAreaAverageTest, CollapsesToAtLeastOnePixel) {
  const Eigen::MatrixXf image = Eigen::MatrixXf::Constant(2, 400, 0.5f);
  const Eigen::MatrixXf result = *ImageDownsampleCalculatorWithAreaAverage::Run(image, 4);
  EXPECT_EQ(result.rows(), 1);
  EXPECT_EQ(result.cols(), 4);
  EXPECT_NEAR(result(0, 0), 0.5f, 1e-6f);
}

TEST(ImageDownsampleCalculatorWithAreaAverageTest, RejectsInvalidArguments) {
  EXPECT_EQ(ImageDownsampleCalculatorWithAreaAverage::Run(Eigen::MatrixXf(), 10), nullptr);
  EXPECT_EQ(ImageDownsampleCalculatorWithAreaAverage::Run(Eigen::MatrixXf::Zero(4, 4), 0), nullptr);
}

}  // namespace phase::core::geometry
