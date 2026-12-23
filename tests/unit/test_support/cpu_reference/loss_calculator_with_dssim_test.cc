#include "test_support/cpu_reference/loss_calculator_with_dssim.h"

#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/rendered_image.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

struct LossCalculatorWithDssimTest {
  static constexpr int kWidth_ = 16;
  static constexpr int kHeight_ = 12;
};

static domain::frame::RenderedImage MakeUnitRangeImage(int width, int height, std::uint32_t seed) {
  test_support::UniformSampler sampler(seed);
  domain::frame::RenderedImage image;
  for (auto* channel : {&image.red(), &image.green(), &image.blue()}) {
    channel->resize(height, width);
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        (*channel)(y, x) = sampler.Sample(0.0f, 1.0f);
      }
    }
  }
  return image;
}

static domain::frame::RenderedImage MakeNoisyCopy(const domain::frame::RenderedImage& base,
                                                  float noise, std::uint32_t seed) {
  test_support::UniformSampler sampler(seed);
  domain::frame::RenderedImage image = base;
  for (auto* channel : {&image.red(), &image.green(), &image.blue()}) {
    for (Eigen::Index col = 0; col < channel->cols(); ++col) {
      for (Eigen::Index row = 0; row < channel->rows(); ++row) {
        (*channel)(row, col) += sampler.Sample(-noise, noise);
      }
    }
  }
  return image;
}

static double ReferenceChannelSsimSum(const Eigen::MatrixXf& x, const Eigen::MatrixXf& y) {
  const double c1 = 0.01 * 0.01;
  const double c2 = 0.03 * 0.03;
  const int radius = 5;
  const double sigma = 1.5;
  double sum = 0.0;
  for (Eigen::Index row = 0; row < x.rows(); ++row) {
    for (Eigen::Index col = 0; col < x.cols(); ++col) {
      double mass = 0.0;
      double sum_x = 0.0;
      double sum_y = 0.0;
      double sum_xx = 0.0;
      double sum_yy = 0.0;
      double sum_xy = 0.0;
      for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
          const Eigen::Index source_row = row + dy;
          const Eigen::Index source_col = col + dx;
          if (source_row < 0 || source_row >= x.rows() || source_col < 0 ||
              source_col >= x.cols()) {
            continue;
          }
          const double weight = std::exp(-(dx * dx + dy * dy) / (2.0 * sigma * sigma));
          const double value_x = x(source_row, source_col);
          const double value_y = y(source_row, source_col);
          mass += weight;
          sum_x += weight * value_x;
          sum_y += weight * value_y;
          sum_xx += weight * value_x * value_x;
          sum_yy += weight * value_y * value_y;
          sum_xy += weight * value_x * value_y;
        }
      }
      const double mean_x = sum_x / mass;
      const double mean_y = sum_y / mass;
      const double variance_x = sum_xx / mass - mean_x * mean_x;
      const double variance_y = sum_yy / mass - mean_y * mean_y;
      const double covariance = sum_xy / mass - mean_x * mean_y;
      sum += ((2.0 * mean_x * mean_y + c1) * (2.0 * covariance + c2)) /
             ((mean_x * mean_x + mean_y * mean_y + c1) * (variance_x + variance_y + c2));
    }
  }
  return sum;
}

static double ReferenceDssim(const domain::frame::RenderedImage& rendered,
                             const domain::frame::RenderedImage& target) {
  const double element_count = 3.0 * static_cast<double>(rendered.red().size());
  const double ssim_sum = ReferenceChannelSsimSum(rendered.red(), target.red()) +
                          ReferenceChannelSsimSum(rendered.green(), target.green()) +
                          ReferenceChannelSsimSum(rendered.blue(), target.blue());
  return 0.5 * (1.0 - ssim_sum / element_count);
}

static Eigen::MatrixXf& Channel(domain::frame::RenderedImage* image, int channel) {
  if (channel == 0) {
    return image->red();
  }
  return channel == 1 ? image->green() : image->blue();
}

static const Eigen::MatrixXf& Channel(const domain::frame::RenderedImage& image, int channel) {
  if (channel == 0) {
    return image.red();
  }
  return channel == 1 ? image.green() : image.blue();
}

TEST(LossCalculatorWithDssim, MatchesDirectReferenceOnRandomImages) {
  for (const auto& seed : {1u, 2u, 3u}) {
    const domain::frame::RenderedImage target = MakeUnitRangeImage(
        LossCalculatorWithDssimTest::kWidth_, LossCalculatorWithDssimTest::kHeight_, seed);
    const domain::frame::RenderedImage unrelated = MakeUnitRangeImage(
        LossCalculatorWithDssimTest::kWidth_, LossCalculatorWithDssimTest::kHeight_, seed + 100u);
    const domain::frame::RenderedImage correlated = MakeNoisyCopy(target, 0.15f, seed + 200u);
    for (const auto* rendered : {&unrelated, &correlated}) {
      const double reference = ReferenceDssim(*rendered, target);
      const domain::frame::ImageLoss loss = *LossCalculatorWithDssim::Run(*rendered, target);
      EXPECT_NEAR(loss.value(), reference, 1e-12) << "seed " << seed;
      EXPECT_GT(loss.value(), 0.0);
      EXPECT_LT(loss.value(), 1.0);
      EXPECT_EQ(loss.gradient().alpha().size(), 0);
    }
  }
  const domain::frame::RenderedImage small_target = MakeUnitRangeImage(4, 3, 7u);
  const domain::frame::RenderedImage small_rendered = MakeNoisyCopy(small_target, 0.3f, 8u);
  EXPECT_NEAR(LossCalculatorWithDssim::Run(small_rendered, small_target)->value(),
              ReferenceDssim(small_rendered, small_target), 1e-12);
}

TEST(LossCalculatorWithDssim, IsSymmetricAndOrdersByNoise) {
  const domain::frame::RenderedImage target = MakeUnitRangeImage(
      LossCalculatorWithDssimTest::kWidth_, LossCalculatorWithDssimTest::kHeight_, 11u);
  const domain::frame::RenderedImage slightly_noisy = MakeNoisyCopy(target, 0.05f, 12u);
  const domain::frame::RenderedImage very_noisy = MakeNoisyCopy(target, 0.4f, 12u);
  EXPECT_NEAR(LossCalculatorWithDssim::Run(slightly_noisy, target)->value(),
              LossCalculatorWithDssim::Run(target, slightly_noisy)->value(), 1e-15);
  EXPECT_LT(LossCalculatorWithDssim::Run(slightly_noisy, target)->value(),
            LossCalculatorWithDssim::Run(very_noisy, target)->value());
}

TEST(LossCalculatorWithDssim, IdenticalImagesGiveZeroLossAndGradient) {
  const domain::frame::RenderedImage image = MakeUnitRangeImage(
      LossCalculatorWithDssimTest::kWidth_, LossCalculatorWithDssimTest::kHeight_, 21u);
  const domain::frame::ImageLoss loss = *LossCalculatorWithDssim::Run(image, image);
  EXPECT_NEAR(loss.value(), 0.0, 1e-15);
  EXPECT_LE(loss.gradient().red().cwiseAbs().maxCoeff(), 1e-12f);
  EXPECT_LE(loss.gradient().green().cwiseAbs().maxCoeff(), 1e-12f);
  EXPECT_LE(loss.gradient().blue().cwiseAbs().maxCoeff(), 1e-12f);

  domain::frame::RenderedImage constant = image;
  constant.red().setConstant(0.3f);
  constant.green().setConstant(0.0f);
  constant.blue().setConstant(1.0f);
  EXPECT_NEAR(LossCalculatorWithDssim::Run(constant, constant)->value(), 0.0, 1e-15);
}

TEST(LossCalculatorWithDssim, GradientMatchesCentralDifferences) {
  constexpr float kStep = 1e-3f;
  constexpr double kRelativeTolerance = 1e-2;
  constexpr double kAbsoluteTolerance = 1e-7;
  const domain::frame::RenderedImage target = MakeUnitRangeImage(
      LossCalculatorWithDssimTest::kWidth_, LossCalculatorWithDssimTest::kHeight_, 31u);
  for (const auto& noise : {0.1f, 1.0f}) {
    const domain::frame::RenderedImage rendered = MakeNoisyCopy(target, noise, 32u);
    const domain::frame::ImageLoss loss = *LossCalculatorWithDssim::Run(rendered, target);
    int checked = 0;
    int passed = 0;
    double worst_relative_error = 0.0;
    for (int channel = 0; channel < 3; ++channel) {
      for (int y = 0; y < LossCalculatorWithDssimTest::kHeight_; ++y) {
        for (int x = 0; x < LossCalculatorWithDssimTest::kWidth_; ++x) {
          domain::frame::RenderedImage perturbed = rendered;
          float& value = Channel(&perturbed, channel)(y, x);
          const float original = value;
          value = original + kStep;
          const float plus_value = value;
          const double plus_loss = LossCalculatorWithDssim::Run(perturbed, target)->value();
          value = original - kStep;
          const float minus_value = value;
          const double minus_loss = LossCalculatorWithDssim::Run(perturbed, target)->value();
          const double numeric =
              (plus_loss - minus_loss) / (static_cast<double>(plus_value) - minus_value);
          const double analytic = Channel(loss.gradient(), channel)(y, x);
          const double error = std::abs(analytic - numeric);
          const double magnitude = std::max(std::abs(analytic), std::abs(numeric));
          const bool ok = error <= kRelativeTolerance * magnitude + kAbsoluteTolerance;
          ++checked;
          passed += ok ? 1 : 0;
          if (magnitude > kAbsoluteTolerance) {
            worst_relative_error = std::max(worst_relative_error, error / magnitude);
          }
          EXPECT_TRUE(ok) << "channel " << channel << " (" << x << ", " << y
                          << ") analytic=" << analytic << " numeric=" << numeric;
        }
      }
    }
    std::printf("[ FD ] D-SSIM noise %.1f: %d/%d passed, worst relative error %.3g\n", noise,
                passed, checked, worst_relative_error);
    EXPECT_EQ(passed, checked);
  }
}

TEST(LossCalculatorWithDssim, RejectsEmptyOrMismatchedImages) {
  const domain::frame::RenderedImage image = MakeUnitRangeImage(
      LossCalculatorWithDssimTest::kWidth_, LossCalculatorWithDssimTest::kHeight_, 41u);
  EXPECT_EQ(
      LossCalculatorWithDssim::Run(domain::frame::RenderedImage{}, domain::frame::RenderedImage{}),
      nullptr);
  domain::frame::RenderedImage mismatched = image;
  mismatched.blue().resize(LossCalculatorWithDssimTest::kHeight_,
                           LossCalculatorWithDssimTest::kWidth_ - 1);
  EXPECT_EQ(LossCalculatorWithDssim::Run(image, mismatched), nullptr);
}

}  // namespace phase::core::geometry
