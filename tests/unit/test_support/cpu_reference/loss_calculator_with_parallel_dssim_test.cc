#include "test_support/cpu_reference/loss_calculator_with_parallel_dssim.h"

#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/rendered_image.h"
#include "test_support/cpu_reference/loss_calculator_with_dssim.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

static domain::frame::RenderedImage MakePhotoLikeImage(int width, int height, std::uint32_t seed) {
  test_support::UniformSampler sampler(seed);
  const float phase = sampler.Sample(0.0f, 6.0f);
  domain::frame::RenderedImage image;
  for (auto* channel : {&image.red(), &image.green(), &image.blue()}) {
    channel->resize(height, width);
    const float frequency = sampler.Sample(0.05f, 0.3f);
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        const float smooth =
            0.5f + 0.3f * std::sin(frequency * x + phase) * std::cos(0.7f * frequency * y - phase);
        (*channel)(y, x) = std::clamp(smooth + sampler.Sample(-0.1f, 0.1f), 0.0f, 1.0f);
      }
    }
  }
  return image;
}

static domain::frame::RenderedImage Perturb(const domain::frame::RenderedImage& base,
                                            float amplitude, std::uint32_t seed) {
  test_support::UniformSampler sampler(seed);
  domain::frame::RenderedImage image = base;
  for (auto* channel : {&image.red(), &image.green(), &image.blue()}) {
    for (Eigen::Index col = 0; col < channel->cols(); ++col) {
      for (Eigen::Index row = 0; row < channel->rows(); ++row) {
        (*channel)(row, col) =
            std::clamp((*channel)(row, col) + sampler.Sample(-amplitude, amplitude), 0.0f, 1.0f);
      }
    }
  }
  return image;
}

static double RelativeGradientGap(const domain::frame::RenderedImage& golden,
                                  const domain::frame::RenderedImage& actual) {
  double worst = 0.0;
  const Eigen::MatrixXf* golden_planes[3] = {&golden.red(), &golden.green(), &golden.blue()};
  const Eigen::MatrixXf* actual_planes[3] = {&actual.red(), &actual.green(), &actual.blue()};
  for (int channel = 0; channel < 3; ++channel) {
    const double scale = golden_planes[channel]->cwiseAbs().maxCoeff();
    const double gap = (*golden_planes[channel] - *actual_planes[channel]).cwiseAbs().maxCoeff();
    worst = std::max(worst, gap / scale);
  }
  return worst;
}

static std::string FormatScientific(double value) {
  char text[32];
  std::snprintf(text, sizeof(text), "%.3e", value);
  return text;
}

static bool IsBitIdentical(const domain::frame::ImageLoss& left,
                           const domain::frame::ImageLoss& right) {
  return left.value() == right.value() && left.gradient().red() == right.gradient().red() &&
         left.gradient().green() == right.gradient().green() &&
         left.gradient().blue() == right.gradient().blue();
}

struct ImageSize {
  int width;
  int height;
};

class LossCalculatorWithParallelDssimTest : public ::testing::TestWithParam<ImageSize> {};

TEST_P(LossCalculatorWithParallelDssimTest, MatchesTheDoubleGoldenWithinTolerance) {
  constexpr double kValueTolerance = 2e-6;
  constexpr double kGradientRelativeTolerance = 2e-4;
  const ImageSize size = GetParam();
  const domain::frame::RenderedImage target = MakePhotoLikeImage(size.width, size.height, 11u);
  const domain::frame::RenderedImage rendered = Perturb(target, 0.2f, 12u);
  const domain::frame::ImageLoss golden = *LossCalculatorWithDssim::Run(rendered, target);
  const domain::frame::ImageLoss parallel = *LossCalculatorWithParallelDssim::Run(rendered, target);
  const double value_gap = std::abs(parallel.value() - golden.value());
  const double gradient_gap = RelativeGradientGap(golden.gradient(), parallel.gradient());
  RecordProperty("value_gap", FormatScientific(value_gap));
  RecordProperty("gradient_relative_gap", FormatScientific(gradient_gap));
  std::printf("parallel float D-SSIM %dx%d vs double golden: value %.3e, gradient %.3e\n",
              size.width, size.height, value_gap, gradient_gap);
  EXPECT_LE(value_gap, kValueTolerance);
  EXPECT_LE(gradient_gap, kGradientRelativeTolerance);
  EXPECT_EQ(parallel.gradient().alpha().size(), 0);
}

INSTANTIATE_TEST_SUITE_P(Sizes, LossCalculatorWithParallelDssimTest,
                         ::testing::Values(ImageSize{16, 12}, ImageSize{7, 3},
                                           ImageSize{203, 151}));

TEST(LossCalculatorWithParallelDssim, IsBitIdenticalForEveryThreadCountAndRepetition) {
  const domain::frame::RenderedImage target = MakePhotoLikeImage(197, 61, 21u);
  const domain::frame::RenderedImage rendered = Perturb(target, 0.3f, 22u);
  const domain::frame::ImageLoss single =
      *LossCalculatorWithParallelDssim::Run(rendered, target, 1);
  for (const auto& thread_count : {2, 3, 8, 0}) {
    EXPECT_TRUE(IsBitIdentical(
        single, *LossCalculatorWithParallelDssim::Run(rendered, target, thread_count)))
        << thread_count << " threads";
  }
  EXPECT_TRUE(IsBitIdentical(*LossCalculatorWithParallelDssim::Run(rendered, target),
                             *LossCalculatorWithParallelDssim::Run(rendered, target)));
}

TEST(LossCalculatorWithParallelDssim, IsBitIdenticalWhenRunConcurrentlyWithItself) {
  const domain::frame::RenderedImage target = MakePhotoLikeImage(160, 90, 23u);
  const domain::frame::RenderedImage rendered = Perturb(target, 0.3f, 24u);
  const domain::frame::ImageLoss reference =
      *LossCalculatorWithParallelDssim::Run(rendered, target, 1);
  std::vector<domain::frame::ImageLoss> losses(4);
  std::vector<std::thread> callers;
  for (std::size_t caller = 0; caller < losses.size(); ++caller) {
    callers.emplace_back([&rendered, &target, &losses, caller] {
      for (int repetition = 0; repetition < 3; ++repetition) {
        losses[caller] = *LossCalculatorWithParallelDssim::Run(rendered, target);
      }
    });
  }
  for (std::thread& caller : callers) {
    caller.join();
  }
  for (std::size_t caller = 0; caller < losses.size(); ++caller) {
    EXPECT_TRUE(IsBitIdentical(reference, losses[caller])) << "caller " << caller;
  }
}

TEST(LossCalculatorWithParallelDssim, IsZeroForIdenticalImages) {
  const domain::frame::RenderedImage image = MakePhotoLikeImage(40, 30, 31u);
  const domain::frame::ImageLoss loss = *LossCalculatorWithParallelDssim::Run(image, image);
  EXPECT_NEAR(loss.value(), 0.0, 1e-7);
  EXPECT_LE(loss.gradient().red().cwiseAbs().maxCoeff(), 1e-7f);
}

TEST(LossCalculatorWithParallelDssim, SinglePixelStaysNearTheGolden) {
  const domain::frame::RenderedImage target = MakePhotoLikeImage(1, 1, 13u);
  const domain::frame::RenderedImage rendered = Perturb(target, 0.2f, 14u);
  const domain::frame::ImageLoss golden = *LossCalculatorWithDssim::Run(rendered, target);
  const domain::frame::ImageLoss parallel = *LossCalculatorWithParallelDssim::Run(rendered, target);
  EXPECT_LE(std::abs(parallel.value() - golden.value()), 1e-4);
  EXPECT_LE(RelativeGradientGap(golden.gradient(), parallel.gradient()), 1e-2);
}

TEST(LossCalculatorWithParallelDssim, RejectsEmptyAndMismatchedImages) {
  const domain::frame::RenderedImage image = MakePhotoLikeImage(8, 6, 41u);
  EXPECT_EQ(LossCalculatorWithParallelDssim::Run(domain::frame::RenderedImage{},
                                                 domain::frame::RenderedImage{}),
            nullptr);
  domain::frame::RenderedImage smaller = image;
  smaller.blue().resize(5, 8);
  EXPECT_EQ(LossCalculatorWithParallelDssim::Run(image, smaller), nullptr);
}

}  // namespace phase::core::geometry
