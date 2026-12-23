#include "test_support/cpu_reference/loss_calculator_with_l1_dssim.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

#include "domain/frame/rendered_image.h"
#include "test_support/cpu_reference/loss_calculator_with_dssim.h"
#include "test_support/cpu_reference/loss_calculator_with_l1.h"
#include "test_support/cpu_reference/loss_calculator_with_parallel_dssim.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

struct LossCalculatorWithL1DssimTest {
  static constexpr int kWidth_ = 16;
  static constexpr int kHeight_ = 12;
};

TEST(LossCalculatorWithL1Dssim, ZeroWeightIsExactlyL1) {
  const domain::frame::RenderedImage rendered = test_support::MakeRandomImage(
      LossCalculatorWithL1DssimTest::kWidth_, LossCalculatorWithL1DssimTest::kHeight_, false, 1u);
  const domain::frame::RenderedImage target = test_support::MakeRandomImage(
      LossCalculatorWithL1DssimTest::kWidth_, LossCalculatorWithL1DssimTest::kHeight_, false, 2u);
  const domain::frame::ImageLoss l1 = *LossCalculatorWithL1::Run(rendered, target);
  const domain::frame::PhotometricLoss fused =
      *LossCalculatorWithL1Dssim::Run(rendered, target, 0.0f);
  EXPECT_EQ(fused.value(), l1.value());
  EXPECT_EQ(fused.l1_value(), l1.value());
  EXPECT_EQ(fused.dssim_value(), 0.0);
  EXPECT_TRUE(fused.gradient().red() == l1.gradient().red());
  EXPECT_TRUE(fused.gradient().green() == l1.gradient().green());
  EXPECT_TRUE(fused.gradient().blue() == l1.gradient().blue());
  EXPECT_EQ(fused.gradient().alpha().size(), 0);
}

TEST(LossCalculatorWithL1Dssim, CombinesTermsWithWeight) {
  const domain::frame::RenderedImage rendered = test_support::MakeRandomImage(
      LossCalculatorWithL1DssimTest::kWidth_, LossCalculatorWithL1DssimTest::kHeight_, false, 3u);
  const domain::frame::RenderedImage target = test_support::MakeRandomImage(
      LossCalculatorWithL1DssimTest::kWidth_, LossCalculatorWithL1DssimTest::kHeight_, false, 4u);
  const domain::frame::ImageLoss l1 = *LossCalculatorWithL1::Run(rendered, target);
  const domain::frame::ImageLoss dssim = *LossCalculatorWithParallelDssim::Run(rendered, target);
  const domain::frame::ImageLoss golden = *LossCalculatorWithDssim::Run(rendered, target);
  EXPECT_NEAR(dssim.value(), golden.value(), 2e-6);
  for (const auto& weight : {0.2f, 0.5f, 1.0f}) {
    const domain::frame::PhotometricLoss fused =
        *LossCalculatorWithL1Dssim::Run(rendered, target, weight);
    EXPECT_EQ(fused.l1_value(), l1.value());
    EXPECT_EQ(fused.dssim_value(), dssim.value());
    EXPECT_NEAR(fused.value(), (1.0 - weight) * l1.value() + weight * dssim.value(), 1e-15);
    const Eigen::MatrixXf expected_red =
        (1.0f - weight) * l1.gradient().red() + weight * dssim.gradient().red();
    EXPECT_TRUE(fused.gradient().red().isApprox(expected_red, 1e-6f));
    EXPECT_EQ(fused.gradient().green().rows(), LossCalculatorWithL1DssimTest::kHeight_);
    EXPECT_EQ(fused.gradient().blue().cols(), LossCalculatorWithL1DssimTest::kWidth_);
  }
}

TEST(LossCalculatorWithL1Dssim, GradientMatchesCentralDifferences) {
  constexpr float kStep = 1e-3f;
  constexpr float kWeight = 0.2f;
  const domain::frame::RenderedImage target = test_support::MakeRandomImage(
      LossCalculatorWithL1DssimTest::kWidth_, LossCalculatorWithL1DssimTest::kHeight_, false, 5u);
  const domain::frame::RenderedImage rendered = test_support::MakeRandomImage(
      LossCalculatorWithL1DssimTest::kWidth_, LossCalculatorWithL1DssimTest::kHeight_, false, 6u);
  const domain::frame::PhotometricLoss loss =
      *LossCalculatorWithL1Dssim::Run(rendered, target, kWeight);
  int checked = 0;
  for (int y = 0; y < LossCalculatorWithL1DssimTest::kHeight_; ++y) {
    for (int x = 0; x < LossCalculatorWithL1DssimTest::kWidth_; ++x) {
      if (std::abs(rendered.green()(y, x) - target.green()(y, x)) < 4.0f * kStep) {
        continue;
      }
      domain::frame::RenderedImage perturbed = rendered;
      perturbed.green()(y, x) = rendered.green()(y, x) + kStep;
      const float plus_value = perturbed.green()(y, x);
      const double plus_loss = LossCalculatorWithL1Dssim::Run(perturbed, target, kWeight)->value();
      perturbed.green()(y, x) = rendered.green()(y, x) - kStep;
      const float minus_value = perturbed.green()(y, x);
      const double minus_loss = LossCalculatorWithL1Dssim::Run(perturbed, target, kWeight)->value();
      const double numeric =
          (plus_loss - minus_loss) / (static_cast<double>(plus_value) - minus_value);
      const double analytic = loss.gradient().green()(y, x);
      const double magnitude = std::max(std::abs(analytic), std::abs(numeric));
      EXPECT_LE(std::abs(analytic - numeric), 1e-2 * magnitude + 1e-7)
          << "(" << x << ", " << y << ") analytic=" << analytic << " numeric=" << numeric;
      ++checked;
    }
  }
  EXPECT_GT(checked,
            LossCalculatorWithL1DssimTest::kWidth_ * LossCalculatorWithL1DssimTest::kHeight_ / 2);
}

TEST(LossCalculatorWithL1Dssim, RejectsWeightOutsideUnitInterval) {
  const domain::frame::RenderedImage image = test_support::MakeRandomImage(
      LossCalculatorWithL1DssimTest::kWidth_, LossCalculatorWithL1DssimTest::kHeight_, false, 7u);
  EXPECT_EQ(LossCalculatorWithL1Dssim::Run(image, image, -0.1f), nullptr);
  EXPECT_EQ(LossCalculatorWithL1Dssim::Run(image, image, 1.5f), nullptr);
  EXPECT_EQ(LossCalculatorWithL1Dssim::Run(image, image, std::nanf("")), nullptr);
}

}  // namespace phase::core::geometry
