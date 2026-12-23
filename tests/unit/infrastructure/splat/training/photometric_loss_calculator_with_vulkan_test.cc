#include "infrastructure/splat/training/photometric_loss_calculator_with_vulkan.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "core/module/reconstruction/training/gaussian_set_trainer.h"
#include "domain/frame/photometric_loss.h"
#include "domain/frame/rendered_image.h"
#include "infrastructure/splat/splat_test_support.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"
#include "infrastructure/vulkan/vulkan_test_support.h"
#include "test_support/cpu_reference/loss_calculator_with_dssim.h"
#include "test_support/cpu_reference/loss_calculator_with_l1.h"
#include "test_support/cpu_reference/loss_calculator_with_l1_dssim.h"

namespace phase::infrastructure::splat {
using domain::frame::PhotometricLoss;
using domain::frame::RenderedImage;

struct PhotometricLossCalculatorWithVulkanValues {
  static constexpr double kValueTolerance_ = 2e-6;
  static constexpr double kGradientRelativeTolerance_ = 2e-4;
};

static std::shared_ptr<vulkan::VulkanDevice> SharedContext() {
  static const std::shared_ptr<vulkan::VulkanDevice> device =
      vulkan::test_support::CreateValidatedVulkanDevice(vulkan::VulkanDeviceOptions{}).device;
  return device;
}

static RenderedImage MakePhotoLikeImage(int width, int height, std::uint32_t seed) {
  test_support::UniformSampler sampler(seed);
  const float phase = sampler.Sample(0.0f, 6.0f);
  RenderedImage image;
  for (auto* channel : {&image.red(), &image.green(), &image.blue()}) {
    channel->resize(height, width);
    const float frequency = sampler.Sample(0.05f, 0.3f);
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        const float smooth =
            0.5f + 0.3f * std::sin(frequency * x + phase) * std::cos(0.7f * frequency * y - phase);
        const float noise = sampler.Sample(-0.1f, 0.1f);
        (*channel)(y, x) = std::clamp(smooth + noise, 0.0f, 1.0f);
      }
    }
  }
  return image;
}

static RenderedImage Perturb(const RenderedImage& base, float amplitude, std::uint32_t seed) {
  test_support::UniformSampler sampler(seed);
  RenderedImage image = base;
  for (auto* channel : {&image.red(), &image.green(), &image.blue()}) {
    for (Eigen::Index col = 0; col < channel->cols(); ++col) {
      for (Eigen::Index row = 0; row < channel->rows(); ++row) {
        const float noise = sampler.Sample(-amplitude, amplitude);
        (*channel)(row, col) = std::clamp((*channel)(row, col) + noise, 0.0f, 1.0f);
      }
    }
  }
  return image;
}

static PhotometricLoss GoldenLoss(const RenderedImage& rendered, const RenderedImage& target) {
  const float weight = PhotometricLossCalculatorWithVulkan::kDssimWeight_;
  const float l2_weight = PhotometricLossCalculatorWithVulkan::kL2Weight_;
  const domain::frame::ImageLoss l1 = *core::geometry::LossCalculatorWithL1::Run(rendered, target);
  const domain::frame::ImageLoss dssim =
      *core::geometry::LossCalculatorWithDssim::Run(rendered, target);
  const double count = 3.0 * static_cast<double>(rendered.red().size());
  double squared = 0.0;
  for (const auto& planes : {std::make_pair(&rendered.red(), &target.red()),
                             std::make_pair(&rendered.green(), &target.green()),
                             std::make_pair(&rendered.blue(), &target.blue())}) {
    squared += (planes.first->cast<double>() - planes.second->cast<double>()).squaredNorm();
  }
  const float l2_scale = static_cast<float>(2.0 * l2_weight / count);
  PhotometricLoss loss;
  loss.set_l1_value(l1.value());
  loss.set_dssim_value(dssim.value());
  loss.set_mean_squared_error(squared / count);
  loss.set_value((1.0 - weight) * l1.value() + weight * dssim.value() +
                 l2_weight * squared / count);
  loss.gradient().red() = (1.0f - weight) * l1.gradient().red() + weight * dssim.gradient().red() +
                          l2_scale * (rendered.red() - target.red());
  loss.gradient().green() = (1.0f - weight) * l1.gradient().green() +
                            weight * dssim.gradient().green() +
                            l2_scale * (rendered.green() - target.green());
  loss.gradient().blue() = (1.0f - weight) * l1.gradient().blue() +
                           weight * dssim.gradient().blue() +
                           l2_scale * (rendered.blue() - target.blue());
  return loss;
}

static double RelativeGradientGap(const RenderedImage& golden, const RenderedImage& actual) {
  double worst = 0.0;
  const Eigen::MatrixXf* golden_planes[3] = {&golden.red(), &golden.green(), &golden.blue()};
  const Eigen::MatrixXf* actual_planes[3] = {&actual.red(), &actual.green(), &actual.blue()};
  for (int channel = 0; channel < 3; ++channel) {
    if (actual_planes[channel]->rows() != golden_planes[channel]->rows() ||
        actual_planes[channel]->cols() != golden_planes[channel]->cols()) {
      return 1e30;
    }
    const double scale = golden_planes[channel]->cwiseAbs().maxCoeff();
    const double gap = (*golden_planes[channel] - *actual_planes[channel]).cwiseAbs().maxCoeff();
    worst = std::max(worst, gap / scale);
  }
  return worst;
}

struct ImageSize {
  int width;
  int height;
};

class PhotometricLossCalculatorWithVulkanTest : public ::testing::TestWithParam<ImageSize> {};

TEST_P(PhotometricLossCalculatorWithVulkanTest, MatchesTheDoubleGoldenWithinTolerance) {
  const std::shared_ptr<vulkan::VulkanDevice> context = SharedContext();
  if (context == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  PhotometricLossCalculatorWithVulkan calculator(context);
  EXPECT_EQ(calculator.backend_name(), "vulkan");
  const ImageSize size = GetParam();
  const RenderedImage target = MakePhotoLikeImage(size.width, size.height, 51u);
  const RenderedImage rendered = Perturb(target, 0.2f, 52u);
  const PhotometricLoss golden = GoldenLoss(rendered, target);
  const PhotometricLoss vulkan = calculator.Run(rendered, target);
  const double value_gap = std::max(
      {std::abs(vulkan.value() - golden.value()), std::abs(vulkan.l1_value() - golden.l1_value()),
       std::abs(vulkan.dssim_value() - golden.dssim_value()),
       std::abs(vulkan.mean_squared_error() - golden.mean_squared_error())});
  const double gradient_gap = RelativeGradientGap(golden.gradient(), vulkan.gradient());
  RecordProperty("value_gap", test_support::FormatScientific(value_gap));
  RecordProperty("gradient_relative_gap", test_support::FormatScientific(gradient_gap));
  std::printf("Vulkan photometric loss %dx%d vs double golden: value %.3e, gradient %.3e\n",
              size.width, size.height, value_gap, gradient_gap);
  EXPECT_LE(value_gap, PhotometricLossCalculatorWithVulkanValues::kValueTolerance_);
  EXPECT_LE(gradient_gap, PhotometricLossCalculatorWithVulkanValues::kGradientRelativeTolerance_);
  EXPECT_EQ(vulkan.gradient().alpha().size(), 0);
}

INSTANTIATE_TEST_SUITE_P(Sizes, PhotometricLossCalculatorWithVulkanTest,
                         ::testing::Values(ImageSize{16, 12}, ImageSize{7, 3}, ImageSize{203, 151},
                                           ImageSize{800, 533}));

TEST(PhotometricLossCalculatorWithVulkan, SinglePixelStaysNearTheGolden) {
  const std::shared_ptr<vulkan::VulkanDevice> context = SharedContext();
  if (context == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  PhotometricLossCalculatorWithVulkan calculator(context);
  const RenderedImage target = MakePhotoLikeImage(1, 1, 53u);
  const RenderedImage rendered = Perturb(target, 0.2f, 54u);
  const PhotometricLoss golden = GoldenLoss(rendered, target);
  const PhotometricLoss vulkan = calculator.Run(rendered, target);
  EXPECT_LE(std::abs(vulkan.value() - golden.value()), 1e-4);
  EXPECT_LE(RelativeGradientGap(golden.gradient(), vulkan.gradient()), 1e-2);
}

TEST(PhotometricLossCalculatorWithVulkan, IsBitIdenticalAcrossRunsAndSizeChanges) {
  const std::shared_ptr<vulkan::VulkanDevice> context = SharedContext();
  if (context == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  PhotometricLossCalculatorWithVulkan calculator(context);
  const RenderedImage target = MakePhotoLikeImage(97, 61, 61u);
  const RenderedImage rendered = Perturb(target, 0.3f, 62u);
  const PhotometricLoss first = calculator.Run(rendered, target);
  const RenderedImage other = MakePhotoLikeImage(31, 17, 63u);
  calculator.Run(Perturb(other, 0.1f, 64u), other);
  const PhotometricLoss second = calculator.Run(rendered, target);
  PhotometricLossCalculatorWithVulkan fresh(context);
  const PhotometricLoss third = fresh.Run(rendered, target);
  for (const auto* repeat : {&second, &third}) {
    EXPECT_EQ(repeat->value(), first.value());
    EXPECT_EQ(repeat->l1_value(), first.l1_value());
    EXPECT_EQ(repeat->dssim_value(), first.dssim_value());
    EXPECT_TRUE(test_support::IsBitIdentical(repeat->gradient(), first.gradient()));
  }
}

TEST(PhotometricLossCalculatorWithVulkan, RejectsInvalidInputs) {
  EXPECT_THROW(PhotometricLossCalculatorWithVulkan(nullptr), std::invalid_argument);
  const std::shared_ptr<vulkan::VulkanDevice> context = SharedContext();
  if (context == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  PhotometricLossCalculatorWithVulkan calculator(context);
  const RenderedImage image = MakePhotoLikeImage(8, 6, 91u);
  RenderedImage smaller = image;
  smaller.green().resize(5, 8);
  EXPECT_THROW(calculator.Run(image, smaller), std::invalid_argument);
  EXPECT_THROW(calculator.Run(RenderedImage{}, RenderedImage{}), std::invalid_argument);
}

TEST(PhotometricLossCalculatorWithVulkan, RecordsTheW16RenderSizeCost) {
  const std::shared_ptr<vulkan::VulkanDevice> context = SharedContext();
  if (context == nullptr) {
    GTEST_SKIP() << "Vulkan is unavailable on this host.";
  }
  PhotometricLossCalculatorWithVulkan calculator(context);
  const RenderedImage target = MakePhotoLikeImage(800, 533, 101u);
  const RenderedImage rendered = Perturb(target, 0.2f, 102u);
  calculator.Run(rendered, target);
  constexpr int kRepeats = 5;
  double vulkan_best = 1e30;
  double cpu_best = 1e30;
  double golden_best = 1e30;
  for (int repeat = 0; repeat < kRepeats; ++repeat) {
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    calculator.Run(rendered, target);
    const std::chrono::steady_clock::time_point vulkan_end = std::chrono::steady_clock::now();
    core::geometry::LossCalculatorWithL1Dssim::Run(
        rendered, target, PhotometricLossCalculatorWithVulkan::kDssimWeight_);
    const std::chrono::steady_clock::time_point cpu_end = std::chrono::steady_clock::now();
    GoldenLoss(rendered, target);
    const std::chrono::steady_clock::time_point golden_end = std::chrono::steady_clock::now();
    vulkan_best = std::min(vulkan_best, std::chrono::duration<double>(vulkan_end - start).count());
    cpu_best = std::min(cpu_best, std::chrono::duration<double>(cpu_end - vulkan_end).count());
    golden_best =
        std::min(golden_best, std::chrono::duration<double>(golden_end - cpu_end).count());
  }
  RecordProperty("vulkan_ms", std::to_string(1e3 * vulkan_best));
  RecordProperty("cpu_parallel_float_ms", std::to_string(1e3 * cpu_best));
  RecordProperty("cpu_double_golden_ms", std::to_string(1e3 * golden_best));
  std::printf(
      "800x533 L1+D-SSIM+L2: Vulkan %.2f ms, CPU parallel float %.2f ms, double golden %.2f ms\n",
      1e3 * vulkan_best, 1e3 * cpu_best, 1e3 * golden_best);
  EXPECT_GT(vulkan_best, 0.0);
}

}  // namespace phase::infrastructure::splat
