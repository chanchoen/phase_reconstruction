#include "infrastructure/splat/training/splat_rasterizer_with_vulkan.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "core/geometry/metric/image_metric_calculator.h"
#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "core/ports/reconstruction/splat_training_rasterizer.h"
#include "domain/frame/loss_weight_plane.h"
#include "domain/frame/photometric_loss.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/splat/adam_optimizer_state.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/render_settings.h"
#include "domain/splat/splat_contributions.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/splat/splat_test_support.h"
#include "infrastructure/splat/training/gaussian_parameter_updater_with_vulkan.h"
#include "infrastructure/splat/training/resident_gradient_test_support.h"
#include "infrastructure/splat/training/splat_densify_kernels.h"
#include "infrastructure/splat/training/splat_rasterizer_factory_with_vulkan.h"
#include "infrastructure/vulkan/vulkan_test_support.h"
#include "test_support/code_view_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"
#include "test_support/host_training_rasterizer.h"

namespace phase::infrastructure::splat {
using domain::frame::RenderedImage;
using domain::splat::GaussianSetGradients;
using domain::splat::RenderSettings;

struct SplatRasterizerWithVulkanValues {
  static constexpr float kImageTolerance_ = 1e-4f;
  static constexpr float kGradientRelativeTolerance_ = 2e-5f;
  static constexpr float kBandGradientRelativeTolerance_ = 1e-6f;
};

static std::shared_ptr<vulkan::VulkanDevice> SharedDevice() {
  static const std::shared_ptr<vulkan::VulkanDevice> device =
      vulkan::test_support::CreateValidatedVulkanDevice(vulkan::VulkanDeviceOptions{}).device;
  return device;
}

static std::shared_ptr<SplatRasterizerWithVulkan> SharedRasterizer() {
  if (SharedDevice() == nullptr) {
    return nullptr;
  }
  static const std::shared_ptr<SplatRasterizerWithVulkan> rasterizer =
      std::make_shared<SplatRasterizerWithVulkan>(SharedDevice());
  return rasterizer;
}

static float RelativeDifference(const Eigen::MatrixXf& reference, const Eigen::MatrixXf& actual,
                                float scale_floor = 0.0f) {
  if (reference.rows() != actual.rows() || reference.cols() != actual.cols() ||
      !actual.allFinite()) {
    return std::numeric_limits<float>::infinity();
  }
  if (reference.size() == 0) {
    return 0.0f;
  }
  const float difference = (reference - actual).cwiseAbs().maxCoeff();
  const float scale = std::max(reference.cwiseAbs().maxCoeff(), scale_floor);
  if (difference == 0.0f) {
    return 0.0f;
  }
  return scale > 0.0f ? difference / scale : std::numeric_limits<float>::infinity();
}

static float WorstGradientDifference(const GaussianSetGradients& reference,
                                     const GaussianSetGradients& actual) {
  const float log_scale_scale = reference.log_scales().cwiseAbs().maxCoeff();
  return std::max({RelativeDifference(reference.positions(), actual.positions()),
                   RelativeDifference(reference.log_scales(), actual.log_scales()),
                   RelativeDifference(reference.rotations(), actual.rotations(), log_scale_scale),
                   RelativeDifference(reference.logit_opacities(), actual.logit_opacities()),
                   RelativeDifference(reference.sh_coefficients(), actual.sh_coefficients()),
                   RelativeDifference(reference.camera_pose(), actual.camera_pose())});
}

static void ExpectGradientsMatch(const GaussianSetGradients& reference,
                                 const GaussianSetGradients& actual) {
  const float log_scale_scale = reference.log_scales().cwiseAbs().maxCoeff();
  EXPECT_LE(RelativeDifference(reference.positions(), actual.positions()),
            SplatRasterizerWithVulkanValues::kGradientRelativeTolerance_);
  EXPECT_LE(RelativeDifference(reference.log_scales(), actual.log_scales()),
            SplatRasterizerWithVulkanValues::kGradientRelativeTolerance_);
  EXPECT_LE(RelativeDifference(reference.rotations(), actual.rotations(), log_scale_scale),
            SplatRasterizerWithVulkanValues::kGradientRelativeTolerance_);
  EXPECT_LE(RelativeDifference(reference.logit_opacities(), actual.logit_opacities()),
            SplatRasterizerWithVulkanValues::kGradientRelativeTolerance_);
  EXPECT_LE(RelativeDifference(reference.sh_coefficients(), actual.sh_coefficients()),
            SplatRasterizerWithVulkanValues::kGradientRelativeTolerance_);
  EXPECT_LE(RelativeDifference(reference.camera_pose(), actual.camera_pose()),
            SplatRasterizerWithVulkanValues::kGradientRelativeTolerance_);
}

template <typename Field>
static bool IsBitIdenticalField(const Field& left, const Field& right) {
  return left.rows() == right.rows() && left.cols() == right.cols() &&
         std::memcmp(left.data(), right.data(), left.size() * sizeof(float)) == 0;
}

static bool AreBitIdentical(const GaussianSetGradients& left, const GaussianSetGradients& right) {
  return IsBitIdenticalField(left.positions(), right.positions()) &&
         IsBitIdenticalField(left.log_scales(), right.log_scales()) &&
         IsBitIdenticalField(left.rotations(), right.rotations()) &&
         IsBitIdenticalField(left.logit_opacities(), right.logit_opacities()) &&
         IsBitIdenticalField(left.sh_coefficients(), right.sh_coefficients()) &&
         IsBitIdenticalField(left.camera_pose(), right.camera_pose());
}

template <typename Field>
static std::string DescribeField(const char* name, const Field& left, const Field& right) {
  if (left.rows() != right.rows() || left.cols() != right.cols()) {
    return std::string(name) + ": shapes differ\n";
  }
  std::size_t bit_differences = 0;
  std::size_t signed_zero_differences = 0;
  float max_difference = 0.0f;
  for (Eigen::Index index = 0; index < left.size(); ++index) {
    const float a = left.data()[index];
    const float b = right.data()[index];
    if (std::memcmp(&a, &b, sizeof(float)) != 0) {
      ++bit_differences;
      if (a == 0.0f && b == 0.0f) {
        ++signed_zero_differences;
      }
      max_difference = std::max(max_difference, std::abs(a - b));
    }
  }
  if (bit_differences == 0) {
    return "";
  }
  return std::string(name) + ": " + std::to_string(bit_differences) + " of " +
         std::to_string(left.size()) + " differ (" + std::to_string(signed_zero_differences) +
         " only in the sign of zero), max abs " + test_support::FormatScientific(max_difference) +
         "\n";
}

static std::string DescribeDifference(const GaussianSetGradients& left,
                                      const GaussianSetGradients& right) {
  return DescribeField("positions", left.positions(), right.positions()) +
         DescribeField("log_scales", left.log_scales(), right.log_scales()) +
         DescribeField("rotations", left.rotations(), right.rotations()) +
         DescribeField("logit_opacities", left.logit_opacities(), right.logit_opacities()) +
         DescribeField("sh_coefficients", left.sh_coefficients(), right.sh_coefficients()) +
         DescribeField("camera_pose", left.camera_pose(), right.camera_pose());
}

static domain::frame::RgbImage MakeTargetCodes(int width, int height, std::uint32_t seed) {
  RenderedImage target = test_support::MakeRandomImageGradient(width, height, seed, false);
  target.red() = target.red().cwiseAbs().cwiseMin(1.0f);
  target.green() = target.green().cwiseAbs().cwiseMin(1.0f);
  target.blue() = target.blue().cwiseAbs().cwiseMin(1.0f);
  return *phase::test_support::MakeCodeImage(target).codes();
}

static domain::frame::LossWeightPlane MakeLossWeight(int width, int height) {
  domain::frame::LossWeightPlane weight(height, width);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const bool is_border = x < width / 6 || y < height / 5 || x >= width - width / 7;
      weight(y, x) = is_border ? 0 : static_cast<std::uint8_t>(40 + (7 * x + 3 * y) % 216);
    }
  }
  return weight;
}

static RenderedImage WeightedImage(const RenderedImage& image, const Eigen::MatrixXf& weight) {
  RenderedImage weighted;
  weighted.red() = image.red().cwiseProduct(weight);
  weighted.green() = image.green().cwiseProduct(weight);
  weighted.blue() = image.blue().cwiseProduct(weight);
  return weighted;
}

static RenderedImage OracleImageGradient(SplatRasterizerWithVulkan& vulkan,
                                         const RenderedImage& image,
                                         const domain::frame::RgbImage& codes,
                                         const domain::frame::LossWeightPlane& loss_weight,
                                         domain::frame::PhotometricLoss* loss) {
  const int width = static_cast<int>(image.red().cols());
  const int height = static_cast<int>(image.red().rows());
  const RenderedImage target =
      *phase::test_support::HostTrainingRasterizer::TargetOfCodes(codes, width, height);
  const std::unique_ptr<core::ports::PhotometricLossCalculator> calculator =
      vulkan.CreatePhotometricLossCalculator();
  if (loss_weight.size() == 0) {
    *loss = calculator->Run(image, target);
    return loss->gradient();
  }
  const Eigen::MatrixXf weight =
      *phase::test_support::HostTrainingRasterizer::WeightOfPlane(loss_weight, width, height);
  *loss = calculator->Run(WeightedImage(image, weight), WeightedImage(target, weight));
  return WeightedImage(loss->gradient(), weight);
}

static GaussianSetGradients OracleGradients(
    SplatRasterizerWithVulkan& vulkan, const domain::splat::GaussianSet& gaussians,
    const domain::frame::PinholeCamera& camera, const RenderSettings& settings,
    const RenderedImage& vulkan_image, const domain::frame::RgbImage& codes,
    const domain::frame::LossWeightPlane& loss_weight, domain::frame::PhotometricLoss* loss) {
  const RenderedImage image_gradient =
      OracleImageGradient(vulkan, vulkan_image, codes, loss_weight, loss);
  infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
  const core::ports::SplatRasterizerForwardResult cpu_forward =
      *cpu.Forward(gaussians, camera, settings);
  return *cpu.Backward(gaussians, camera, settings, cpu_forward.cache(), image_gradient);
}

static std::optional<core::ports::SplatRasterizerLossAndBackwardResult> ResidentLossAndBackward(
    SplatRasterizerWithVulkan& vulkan, const domain::splat::GaussianSet& gaussians,
    const domain::frame::PinholeCamera& camera, const RenderSettings& settings,
    std::shared_ptr<const core::ports::SplatRasterizerCache> cache,
    const domain::frame::RgbImage& codes, const domain::frame::LossWeightPlane& loss_weight) {
  GaussianParameterUpdaterWithVulkan updater(vulkan.device());
  updater.Load(gaussians, domain::splat::AdamOptimizerState{});
  EXPECT_TRUE(vulkan.BindResidentParameters(&updater));
  std::optional<core::ports::SplatRasterizerLossAndBackwardResult> result;
  try {
    result =
        vulkan.LossAndBackward(gaussians, camera, settings, std::move(cache), codes, loss_weight);
  } catch (...) {
    vulkan.BindResidentParameters(nullptr);
    throw;
  }
  if (result.has_value()) {
    const domain::frame::CameraPoseVector camera_pose = result->gradients().camera_pose();
    SplatPreparationResourcesWithVulkan readback(*vulkan.device());
    result->gradients() = test_support::ReadResidentGradients(
        *vulkan.device(), readback, *updater.resident_gaussians(),
        std::min(gaussians.sh_degree(), settings.max_sh_degree()));
    result->gradients().set_camera_pose(camera_pose);
  }
  vulkan.BindResidentParameters(nullptr);
  return result;
}

TEST(SplatRasterizerWithVulkan, MatchesTheCpuPortWithinContractTolerances) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  struct Scene {
    int width;
    int height;
    int gaussian_count;
    int sh_degree;
    std::uint32_t seed;
  };
  const Scene scenes[] = {{64, 48, 150, 3, 71u}, {70, 45, 400, 1, 13u}, {160, 120, 3000, 3, 41u}};
  float worst_image = 0.0f;
  float worst_gradient = 0.0f;
  for (const auto& scene : scenes) {
    SCOPED_TRACE(std::to_string(scene.width) + "x" + std::to_string(scene.height));
    const domain::frame::PinholeCamera camera =
        test_support::MakeTiltedCamera(scene.width, scene.height, 0.9f * scene.width);
    domain::splat::GaussianSet gaussians = test_support::GenerateOverlappingScene(
        camera, scene.gaussian_count, scene.sh_degree, scene.seed);
    test_support::AppendOffFrustumGaussian(&gaussians, camera);
    const RenderSettings settings = test_support::MakeSettings(camera);
    const domain::frame::RgbImage codes = MakeTargetCodes(scene.width, scene.height, 13u);

    infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
    const core::ports::SplatRasterizerForwardResult cpu_forward =
        *cpu.Forward(gaussians, camera, settings);

    EXPECT_EQ(vulkan->backend_name(), "vulkan");
    const core::ports::SplatRasterizerForwardResult forward =
        *vulkan->Forward(gaussians, camera, settings);
    EXPECT_NE(forward.cache(), nullptr);
    const test_support::ImageDifference difference =
        test_support::CompareImages(cpu_forward.image(), forward.image());
    EXPECT_LE(difference.max_absolute, SplatRasterizerWithVulkanValues::kImageTolerance_);
    domain::frame::PhotometricLoss oracle_loss;
    const GaussianSetGradients cpu_gradients = OracleGradients(
        *vulkan, gaussians, camera, settings, forward.image(), codes, {}, &oracle_loss);
    const GaussianSetGradients gradients =
        ResidentLossAndBackward(*vulkan, gaussians, camera, settings, forward.cache(), codes, {})
            ->gradients();
    ExpectGradientsMatch(cpu_gradients, gradients);
    EXPECT_GT(cpu_gradients.positions().cwiseAbs().maxCoeff(), 0.0f);
    worst_image = std::max(worst_image, difference.max_absolute);
    worst_gradient = std::max(worst_gradient, WorstGradientDifference(cpu_gradients, gradients));
  }
  RecordProperty("worst_image_max_abs", test_support::FormatScientific(worst_image));
  RecordProperty("worst_gradient_relative", test_support::FormatScientific(worst_gradient));
  std::printf("Vulkan vs CPU rasterizer: image max abs %.3e, gradient relative %.3e\n", worst_image,
              worst_gradient);
  EXPECT_EQ(SharedDevice()->validation_error_count(), 0)
      << vulkan::test_support::ValidationReport(*SharedDevice());
}

static GaussianSetGradients ChainThroughTheSmoothingFilter(
    const domain::splat::GaussianSet& trained, const domain::splat::GaussianSet& baked,
    const GaussianSetGradients& baked_gradients) {
  GaussianSetGradients gradients = baked_gradients;
  const Eigen::MatrixXf& baked_log_scales = baked_gradients.log_scales();
  const Eigen::VectorXf& baked_logit_opacities = baked_gradients.logit_opacities();
  Eigen::MatrixXf& log_scales = gradients.log_scales();
  Eigen::VectorXf& logit_opacities = gradients.logit_opacities();
  for (Eigen::Index row = 0; row < trained.size(); ++row) {
    const double opacity =
        1.0 / (1.0 + std::exp(-static_cast<double>(trained.logit_opacities()(row))));
    const double baked_opacity =
        1.0 / (1.0 + std::exp(-static_cast<double>(baked.logit_opacities()(row))));
    const double logit_gradient = baked_logit_opacities(row);
    for (Eigen::Index axis = 0; axis < 3; ++axis) {
      const double trained_squared = std::exp(2.0 * trained.log_scales()(row, axis));
      const double drawn_squared = std::exp(2.0 * baked.log_scales()(row, axis));
      const double variance = drawn_squared - trained_squared;
      log_scales(row, axis) =
          static_cast<float>(baked_log_scales(row, axis) * trained_squared / drawn_squared +
                             logit_gradient * variance / (drawn_squared * (1.0 - baked_opacity)));
    }
    logit_opacities(row) =
        static_cast<float>(logit_gradient * (1.0 - opacity) / (1.0 - baked_opacity));
  }
  return gradients;
}

TEST(SplatRasterizerWithVulkan, SmoothedResidentSetMatchesTheCpuPortOnItsBakedSet) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(64, 48, 0.9f * 64);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 300, 2, 17u);
  const RenderSettings settings = test_support::MakeSettings(camera);
  const domain::frame::RgbImage codes = MakeTargetCodes(64, 48, 23u);
  const domain::frame::PinholeCamera coarse = test_support::MakeTiltedCamera(16, 12, 0.9f * 16);

  GaussianParameterUpdaterWithVulkan updater(vulkan->device());
  updater.Load(gaussians, domain::splat::AdamOptimizerState{});
  updater.UpdateSmoothingFilter({coarse});
  domain::splat::GaussianSet baked;
  updater.ReadParameters(&baked);
  EXPECT_GT((baked.log_scales() - gaussians.log_scales()).maxCoeff(), 0.1f);
  ASSERT_TRUE(vulkan->BindResidentParameters(&updater));
  std::optional<core::ports::SplatRasterizerForwardResult> forward;
  std::optional<core::ports::SplatRasterizerLossAndBackwardResult> backward;
  try {
    forward = vulkan->Forward(gaussians, camera, settings);
    backward = vulkan->LossAndBackward(gaussians, camera, settings, forward->cache(), codes, {});
  } catch (...) {
    vulkan->BindResidentParameters(nullptr);
    throw;
  }
  ASSERT_TRUE(forward.has_value());
  ASSERT_TRUE(backward.has_value());
  SplatPreparationResourcesWithVulkan readback(*vulkan->device());
  GaussianSetGradients gradients = test_support::ReadResidentGradients(
      *vulkan->device(), readback, *updater.resident_gaussians(), gaussians.sh_degree());
  gradients.set_camera_pose(backward->gradients().camera_pose());
  vulkan->BindResidentParameters(nullptr);

  infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
  const core::ports::SplatRasterizerForwardResult cpu_forward =
      *cpu.Forward(baked, camera, settings);
  EXPECT_LE(test_support::CompareImages(cpu_forward.image(), forward->image()).max_absolute,
            SplatRasterizerWithVulkanValues::kImageTolerance_);
  domain::frame::PhotometricLoss oracle_loss;
  const GaussianSetGradients baked_gradients =
      OracleGradients(*vulkan, baked, camera, settings, forward->image(), codes, {}, &oracle_loss);
  const GaussianSetGradients expected =
      ChainThroughTheSmoothingFilter(gaussians, baked, baked_gradients);
  ExpectGradientsMatch(expected, gradients);
  EXPECT_GT(expected.log_scales().cwiseAbs().maxCoeff(), 0.0f);
  EXPECT_EQ(SharedDevice()->validation_error_count(), 0)
      << vulkan::test_support::ValidationReport(*SharedDevice());
}

TEST(SplatRasterizerWithVulkan, CappedShDegreeMatchesTheCpuPortAndZeroesHigherBands) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(64, 48, 0.9f * 64);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 200, 3, 29u);
  const domain::frame::RgbImage codes = MakeTargetCodes(64, 48, 5u);
  for (int max_degree = 0; max_degree <= 3; ++max_degree) {
    SCOPED_TRACE("max_sh_degree " + std::to_string(max_degree));
    RenderSettings settings = test_support::MakeSettings(camera);
    settings.set_max_sh_degree(max_degree);
    infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
    const core::ports::SplatRasterizerForwardResult cpu_forward =
        *cpu.Forward(gaussians, camera, settings);
    const core::ports::SplatRasterizerForwardResult forward =
        *vulkan->Forward(gaussians, camera, settings);
    EXPECT_LE(test_support::CompareImages(cpu_forward.image(), forward.image()).max_absolute,
              SplatRasterizerWithVulkanValues::kImageTolerance_);
    domain::frame::PhotometricLoss oracle_loss;
    const GaussianSetGradients cpu_gradients = OracleGradients(
        *vulkan, gaussians, camera, settings, forward.image(), codes, {}, &oracle_loss);
    const GaussianSetGradients gradients =
        ResidentLossAndBackward(*vulkan, gaussians, camera, settings, forward.cache(), codes, {})
            ->gradients();
    ExpectGradientsMatch(cpu_gradients, gradients);
    const Eigen::Index used_columns = 3 * (max_degree + 1) * (max_degree + 1);
    const Eigen::Index stored_columns = gaussians.sh_coefficients().cols();
    EXPECT_GT(gradients.sh_coefficients().leftCols(used_columns).cwiseAbs().maxCoeff(), 0.0f);
    if (used_columns < stored_columns) {
      EXPECT_EQ(cpu_gradients.sh_coefficients()
                    .rightCols(stored_columns - used_columns)
                    .cwiseAbs()
                    .maxCoeff(),
                0.0f);
      EXPECT_EQ(gradients.sh_coefficients()
                    .rightCols(stored_columns - used_columns)
                    .cwiseAbs()
                    .maxCoeff(),
                0.0f);
    }
  }
  EXPECT_EQ(SharedDevice()->validation_error_count(), 0)
      << vulkan::test_support::ValidationReport(*SharedDevice());
}

TEST(SplatRasterizerWithVulkan, ForwardCacheAndRepeatedCallsAreBitIdentical) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(160, 120, 140.0f);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 3000, 3, 41u);
  const RenderSettings settings = test_support::MakeSettings(camera);
  const domain::frame::RgbImage codes = MakeTargetCodes(160, 120, 17u);
  const core::ports::SplatRasterizerForwardResult first =
      *vulkan->Forward(gaussians, camera, settings);
  const core::ports::SplatRasterizerForwardResult second =
      *vulkan->Forward(gaussians, camera, settings);
  EXPECT_TRUE(test_support::IsBitIdentical(first.image(), second.image()));
  EXPECT_FALSE(
      ResidentLossAndBackward(*vulkan, gaussians, camera, settings, first.cache(), codes, {})
          .has_value());
  EXPECT_FALSE(ResidentLossAndBackward(*vulkan, gaussians, camera, settings, nullptr, codes, {})
                   .has_value());
  const core::ports::SplatRasterizerLossAndBackwardResult with_second =
      *ResidentLossAndBackward(*vulkan, gaussians, camera, settings, second.cache(), codes, {});
  const core::ports::SplatRasterizerForwardResult third =
      *vulkan->Forward(gaussians, camera, settings);
  const core::ports::SplatRasterizerLossAndBackwardResult with_third =
      *ResidentLossAndBackward(*vulkan, gaussians, camera, settings, third.cache(), codes, {});
  EXPECT_EQ(with_second.loss().value(), with_third.loss().value());
  EXPECT_TRUE(AreBitIdentical(with_second.gradients(), with_third.gradients()));
}

class SplatRasterizerWithVulkanTest : public ::testing::TestWithParam<int> {};

TEST_P(SplatRasterizerWithVulkanTest, MaskedLossMatchesTheHostWeightedLossOracle) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const int code_scale = GetParam();
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(70, 45, 63.0f);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 400, 1, 13u);
  const RenderSettings settings = test_support::MakeSettings(camera);
  const domain::frame::RgbImage codes = MakeTargetCodes(70 * code_scale, 45 * code_scale, 5u);
  const domain::frame::LossWeightPlane loss_weight =
      MakeLossWeight(70 * code_scale, 45 * code_scale);

  const core::ports::SplatRasterizerForwardResult forward =
      *vulkan->Forward(gaussians, camera, settings);
  domain::frame::PhotometricLoss oracle_loss;
  const GaussianSetGradients oracle = OracleGradients(
      *vulkan, gaussians, camera, settings, forward.image(), codes, loss_weight, &oracle_loss);
  const core::ports::SplatRasterizerLossAndBackwardResult masked = *ResidentLossAndBackward(
      *vulkan, gaussians, camera, settings, forward.cache(), codes, loss_weight);
  EXPECT_NEAR(masked.loss().value(), oracle_loss.value(), 1e-6 * oracle_loss.value());
  EXPECT_NEAR(masked.loss().l1_value(), oracle_loss.l1_value(), 1e-6 * oracle_loss.l1_value());
  EXPECT_NEAR(masked.loss().dssim_value(), oracle_loss.dssim_value(),
              1e-6 * oracle_loss.dssim_value());
  EXPECT_NEAR(masked.loss().mean_squared_error(), oracle_loss.mean_squared_error(),
              1e-6 * oracle_loss.mean_squared_error());
  ExpectGradientsMatch(oracle, masked.gradients());

  const std::optional<domain::frame::PhotometricLoss> cpu_loss =
      phase::test_support::HostTrainingRasterizer::LossOfCodes(forward.image(), codes, loss_weight);
  ASSERT_TRUE(cpu_loss.has_value());
  EXPECT_NEAR(masked.loss().value(), cpu_loss->value(), 1e-5 * cpu_loss->value());

  const core::ports::SplatRasterizerForwardResult again =
      *vulkan->Forward(gaussians, camera, settings);
  const core::ports::SplatRasterizerLossAndBackwardResult unmasked =
      *ResidentLossAndBackward(*vulkan, gaussians, camera, settings, again.cache(), codes, {});
  EXPECT_LT(masked.loss().value(), unmasked.loss().value());
  EXPECT_FALSE(AreBitIdentical(masked.gradients(), unmasked.gradients()));
  EXPECT_EQ(SharedDevice()->validation_error_count(), 0)
      << vulkan::test_support::ValidationReport(*SharedDevice());
}

INSTANTIATE_TEST_SUITE_P(AtAndAboveTheRenderSize, SplatRasterizerWithVulkanTest,
                         ::testing::Values(1, 2));

TEST(SplatRasterizerWithVulkan, AFullWeightMaskIsBitIdenticalToNoMask) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(70, 45, 63.0f);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 400, 1, 31u);
  const RenderSettings settings = test_support::MakeSettings(camera);
  const domain::frame::RgbImage codes = MakeTargetCodes(140, 90, 7u);
  const domain::frame::LossWeightPlane full =
      domain::frame::LossWeightPlane::Constant(90, 140, 255);
  const core::ports::SplatRasterizerForwardResult first =
      *vulkan->ForwardOnDevice(gaussians, camera, settings);
  const core::ports::SplatRasterizerLossAndBackwardResult plain =
      *ResidentLossAndBackward(*vulkan, gaussians, camera, settings, first.cache(), codes, {});
  const core::ports::SplatRasterizerForwardResult second =
      *vulkan->ForwardOnDevice(gaussians, camera, settings);
  const core::ports::SplatRasterizerLossAndBackwardResult weighted =
      *ResidentLossAndBackward(*vulkan, gaussians, camera, settings, second.cache(), codes, full);
  EXPECT_EQ(plain.loss().value(), weighted.loss().value());
  EXPECT_TRUE(AreBitIdentical(plain.gradients(), weighted.gradients()))
      << DescribeDifference(plain.gradients(), weighted.gradients());
}

TEST(SplatRasterizerWithVulkan, DeviceForwardSkipsTheImageAndKeepsTheDeviceLoss) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(70, 45, 63.0f);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 400, 1, 31u);
  const RenderSettings settings = test_support::MakeSettings(camera);
  const domain::frame::RgbImage codes = MakeTargetCodes(70, 45, 7u);

  const core::ports::SplatRasterizerForwardResult host =
      *vulkan->Forward(gaussians, camera, settings);
  const core::ports::SplatRasterizerLossAndBackwardResult host_step =
      *ResidentLossAndBackward(*vulkan, gaussians, camera, settings, host.cache(), codes, {});
  const core::ports::SplatRasterizerForwardResult device =
      *vulkan->ForwardOnDevice(gaussians, camera, settings);
  EXPECT_EQ(device.image().red().size(), 0);
  const core::ports::SplatRasterizerLossAndBackwardResult device_step =
      *ResidentLossAndBackward(*vulkan, gaussians, camera, settings, device.cache(), codes, {});
  EXPECT_EQ(device_step.loss().value(), host_step.loss().value());
  EXPECT_EQ(device_step.loss().gradient().red().size(), 0);
  EXPECT_TRUE(AreBitIdentical(host_step.gradients(), device_step.gradients()))
      << DescribeDifference(host_step.gradients(), device_step.gradients());
  const RenderedImage target =
      *phase::test_support::HostTrainingRasterizer::TargetOfCodes(codes, 70, 45);
  const double host_mean_squared_error =
      core::geometry::ImageMetricCalculator::Run(host.image(), target)->mean_squared_error();
  EXPECT_NEAR(device_step.loss().mean_squared_error(), host_mean_squared_error,
              1e-5 * host_mean_squared_error);
}

struct ResidentStep {
  double loss = 0.0;
  std::vector<float> gradients;
  std::vector<float> densify;
  std::size_t tile_entry_count = 0;
};

class ResidentTraining {
 public:
  explicit ResidentTraining(const domain::splat::GaussianSet& gaussians,
                            VulkanSplatRasterizerOptions options = {})
      : rasterizer_(SharedDevice(), options),
        updater_(SharedDevice()),
        readback_(*SharedDevice()),
        gaussians_(gaussians) {
    updater_.Load(gaussians_, domain::splat::AdamOptimizerState{});
    EXPECT_TRUE(rasterizer_.BindResidentParameters(&updater_));
  }

  ResidentStep Step(const domain::frame::PinholeCamera& camera,
                    const domain::frame::RgbImage& codes) {
    RenderSettings settings = test_support::MakeSettings(camera);
    settings.set_collects_densify_gradients(true);
    settings.set_collects_removal_cost(true);
    const core::ports::SplatRasterizerForwardResult forward =
        *rasterizer_.ForwardOnDevice(gaussians_, camera, settings);
    const core::ports::SplatRasterizerLossAndBackwardResult step =
        *rasterizer_.LossAndBackward(gaussians_, camera, settings, forward.cache(), codes, {});
    const VulkanResidentGaussians& resident = *updater_.resident_gaussians();
    const std::size_t rows = static_cast<std::size_t>(resident.count());
    const std::size_t columns = std::min(VulkanResidentGaussians::kGeometryColumns_ +
                                             static_cast<std::size_t>(resident.sh_column_count()),
                                         kWrittenGradientColumns_);
    ResidentStep result;
    result.loss = step.loss().value();
    result.gradients = Read(*resident.gradients(), columns * rows);
    result.densify = Read(*resident.densify(), SplatDensifyKernels::kDensifyColumns_ * rows);
    result.tile_entry_count = rasterizer_.last_workload().tile_entry_count();
    return result;
  }

  int band_count() const { return rasterizer_.last_workload().band_count(); }

 private:
  static constexpr std::size_t kWrittenGradientColumns_ =
      VulkanResidentGaussians::kGeometryColumns_ + 6;

  std::vector<float> Read(const vulkan::VulkanBuffer& buffer, std::size_t count) {
    return test_support::ReadPreparationValues<float>(*SharedDevice(), readback_, buffer, count);
  }

  SplatRasterizerWithVulkan rasterizer_;
  GaussianParameterUpdaterWithVulkan updater_;
  SplatPreparationResourcesWithVulkan readback_;
  domain::splat::GaussianSet gaussians_;
};

static domain::frame::RgbImage MakeTarget(const domain::frame::PinholeCamera& camera,
                                          std::uint32_t seed) {
  return MakeTargetCodes(camera.width(), camera.height(), seed);
}

TEST(SplatRasterizerWithVulkan, RepeatedResidentStepsAreBitIdentical) {
  if (SharedRasterizer() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(70, 45, 63.0f);
  ResidentTraining training(test_support::GenerateOverlappingScene(camera, 400, 1, 13u));
  const domain::frame::RgbImage target = MakeTarget(camera, 5u);
  const ResidentStep first = training.Step(camera, target);
  const ResidentStep second = training.Step(camera, target);
  EXPECT_GT(first.tile_entry_count, 0u);
  EXPECT_EQ(second.tile_entry_count, first.tile_entry_count);
  EXPECT_EQ(second.loss, first.loss);
  EXPECT_EQ(second.gradients, first.gradients);
  std::vector<float> twice = first.densify;
  for (float& value : twice) {
    value *= 2.0f;
  }
  EXPECT_EQ(second.densify, twice);
  EXPECT_EQ(SharedDevice()->validation_error_count(), 0)
      << vulkan::test_support::ValidationReport(*SharedDevice());
}

TEST(SplatRasterizerWithVulkan, AStepBeyondTheEntryCapacityFinishesInBandsWithTheSameResult) {
  if (SharedRasterizer() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::PinholeCamera small = test_support::MakeTiltedCamera(40, 30, 36.0f);
  const domain::frame::PinholeCamera large = test_support::MakeTiltedCamera(640, 480, 576.0f);
  domain::splat::GaussianSet gaussians = test_support::GenerateOverlappingScene(large, 6000, 1, 7u);
  gaussians.log_scales().array() += std::log(4.0f);
  const domain::frame::RgbImage small_target = MakeTarget(small, 3u);
  const domain::frame::RgbImage large_target = MakeTarget(large, 4u);

  ResidentTraining whole(gaussians);
  const ResidentStep whole_small = whole.Step(small, small_target);
  const ResidentStep whole_large = whole.Step(large, large_target);
  VulkanSplatRasterizerOptions banded_options;
  banded_options.set_tile_entry_band_bytes(
      (whole_large.tile_entry_count / 4) *
      VulkanSplatRasterizerOptions::kTileEntryBandBytesPerEntry_);
  ResidentTraining banded(gaussians, banded_options);
  const ResidentStep banded_small = banded.Step(small, small_target);
  const ResidentStep banded_large = banded.Step(large, large_target);

  EXPECT_GT(whole_large.tile_entry_count, 4 * whole_small.tile_entry_count);
  EXPECT_GT(banded.band_count(), 1) << "the large step exceeds the entry capacity";
  EXPECT_EQ(banded_small.loss, whole_small.loss);
  EXPECT_EQ(banded_small.gradients, whole_small.gradients);
  EXPECT_EQ(banded_large.tile_entry_count, whole_large.tile_entry_count);
  EXPECT_EQ(banded_large.loss, whole_large.loss);
  EXPECT_EQ(banded_large.gradients, whole_large.gradients);
  const std::size_t rows = static_cast<std::size_t>(gaussians.size());
  ASSERT_EQ(banded_large.densify.size(), whole_large.densify.size());
  for (std::size_t index = 0; index < whole_large.densify.size(); ++index) {
    if (index / rows == SplatDensifyKernels::kRemovalCostColumn_) {
      EXPECT_NEAR(banded_large.densify[index], whole_large.densify[index],
                  1e-5f * std::abs(whole_large.densify[index]))
          << index;
    } else {
      ASSERT_EQ(banded_large.densify[index], whole_large.densify[index]) << index;
    }
  }
  EXPECT_EQ(SharedDevice()->validation_error_count(), 0)
      << vulkan::test_support::ValidationReport(*SharedDevice());
}

TEST(SplatRasterizerWithVulkan, TileEntryBandsKeepTheResults) {
  const std::shared_ptr<SplatRasterizerWithVulkan> culled = SharedRasterizer();
  if (culled == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanSplatRasterizerOptions banded_options;
  banded_options.set_tile_entry_band_bytes(
      20000 * VulkanSplatRasterizerOptions::kTileEntryBandBytesPerEntry_);
  SplatRasterizerWithVulkan banded(SharedDevice(), banded_options);

  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(213, 147, 190.0f);
  domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 6000, 3, 59u);
  test_support::UniformSampler sampler(61u);
  for (Eigen::Index row = 0; row < gaussians.size(); ++row) {
    if (row % 8 == 0) {
      continue;
    }
    const float opacity = sampler.Sample(0.0005f, 0.06f);
    gaussians.logit_opacities()(row) = std::log(opacity / (1.0f - opacity));
    gaussians.log_scales().row(row).array() += std::log(sampler.Sample(1.0f, 4.0f));
  }
  const RenderSettings settings = test_support::MakeSettings(camera);
  const domain::frame::RgbImage codes = MakeTargetCodes(camera.width(), camera.height(), 19u);
  const core::ports::SplatRasterizerForwardResult culled_forward =
      *culled->Forward(gaussians, camera, settings);
  const core::ports::SplatRasterizerForwardResult banded_forward =
      *banded.Forward(gaussians, camera, settings);
  EXPECT_GT(banded.last_workload().band_count(), 2);
  EXPECT_TRUE(test_support::IsBitIdentical(culled_forward.image(), banded_forward.image()));
  const GaussianSetGradients culled_gradients =
      ResidentLossAndBackward(*culled, gaussians, camera, settings, culled_forward.cache(), codes,
                              {})
          ->gradients();
  const GaussianSetGradients banded_gradients =
      ResidentLossAndBackward(banded, gaussians, camera, settings, banded_forward.cache(), codes,
                              {})
          ->gradients();
  if (vulkan::test_support::SharedVulkanFusesArithmetic()) {
    const float difference = WorstGradientDifference(culled_gradients, banded_gradients);
    std::printf("culled vs banded gradients: relative %.3e\n", difference);
    EXPECT_LE(difference, SplatRasterizerWithVulkanValues::kBandGradientRelativeTolerance_)
        << DescribeDifference(culled_gradients, banded_gradients);
    return;
  }
  EXPECT_TRUE(AreBitIdentical(culled_gradients, banded_gradients))
      << DescribeDifference(culled_gradients, banded_gradients);
}

TEST(SplatRasterizerWithVulkan, RejectsForeignCachesNullDevicesAndInvalidInputs) {
  EXPECT_THROW(SplatRasterizerWithVulkan(nullptr), std::invalid_argument);
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  EXPECT_FALSE(vulkan->device_name().empty());
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(20, 16, 18.0f);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 6, 0, 3u);
  const RenderSettings settings = test_support::MakeSettings(camera);
  const domain::frame::RgbImage codes = MakeTargetCodes(20, 16, 2u);
  infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
  const core::ports::SplatRasterizerForwardResult cpu_forward =
      *cpu.Forward(gaussians, camera, settings);
  EXPECT_THROW(
      ResidentLossAndBackward(*vulkan, gaussians, camera, settings, cpu_forward.cache(), codes, {}),
      std::invalid_argument);
  RenderSettings wrong_size = settings;
  wrong_size.set_image_height(15);
  EXPECT_THROW(vulkan->Forward(gaussians, camera, wrong_size), std::invalid_argument);
  const core::ports::SplatRasterizerForwardResult forward =
      *vulkan->Forward(gaussians, camera, settings);
  EXPECT_THROW(ResidentLossAndBackward(*vulkan, gaussians, camera, settings, forward.cache(),
                                       MakeTargetCodes(19, 16, 2u), {}),
               std::invalid_argument);
  const core::ports::SplatRasterizerForwardResult again =
      *vulkan->Forward(gaussians, camera, settings);
  EXPECT_THROW(ResidentLossAndBackward(*vulkan, gaussians, camera, settings, again.cache(), codes,
                                       MakeLossWeight(19, 16)),
               std::invalid_argument);
}

TEST(SplatRasterizerWithVulkan, FactoryHandsOutOneSharedRasterizer) {
  if (SharedDevice() == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatRasterizerFactoryWithVulkan factory;
  const std::shared_ptr<core::ports::SplatRasterizerBackend> first = factory.Create();
  ASSERT_NE(first, nullptr);
  EXPECT_EQ(first, factory.Create());
  EXPECT_EQ(first->backend_name(), "vulkan");
}

TEST(SplatRasterizerWithVulkan, ReportsItsBudget) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::splat::SplatRasterizerMemoryBudget budget = vulkan->memory_budget();
  EXPECT_GT(budget.bytes(), 0u);
  EXPECT_GT(budget.tile_entry_bytes_bound(), 0u);
  EXPECT_TRUE(budget.IsValid());
}

TEST(SplatRasterizerWithVulkan, ContributionsMatchTheCpuReference) {
  const std::shared_ptr<SplatRasterizerWithVulkan> rasterizer = SharedRasterizer();
  if (rasterizer == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  VulkanSplatRasterizerOptions split_options;
  split_options.set_tile_entry_band_bytes(
      20000 * VulkanSplatRasterizerOptions::kTileEntryBandBytesPerEntry_);
  split_options.set_contribution_weight_bytes(1);
  SplatRasterizerWithVulkan split(SharedDevice(), split_options);

  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(213, 147, 190.0f);
  const domain::splat::GaussianSet gaussians =
      test_support::GenerateOverlappingScene(camera, 6000, 3, 71u);
  const RenderSettings settings = test_support::MakeSettings(camera);
  using LabelImage = Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>;
  LabelImage labels(camera.height(), camera.width());
  for (int y = 0; y < camera.height(); ++y) {
    for (int x = 0; x < camera.width(); ++x) {
      labels(y, x) = x < 50 ? 0u : (x < 120 ? 3u : (y < 70 ? 7u : 100u));
    }
  }
  infrastructure::rendering::SplatRasterizerWithCpuReference reference_rasterizer;
  const std::shared_ptr<domain::splat::SplatContributions> reference =
      reference_rasterizer.Contributions(gaussians, camera, settings, labels,
                                         domain::splat::SplatContributionRowData());
  const std::shared_ptr<domain::splat::SplatContributions> actual = rasterizer->Contributions(
      gaussians, camera, settings, labels, domain::splat::SplatContributionRowData());
  const std::shared_ptr<domain::splat::SplatContributions> split_actual = split.Contributions(
      gaussians, camera, settings, labels, domain::splat::SplatContributionRowData());
  ASSERT_NE(reference, nullptr);
  ASSERT_NE(actual, nullptr);
  ASSERT_NE(split_actual, nullptr);
  EXPECT_GT(split.last_workload().band_count(), 2);

  EXPECT_LE((reference->alpha() - actual->alpha()).cwiseAbs().maxCoeff(),
            SplatRasterizerWithVulkanValues::kImageTolerance_);
  EXPECT_LE(RelativeDifference(reference->expected_depth(), actual->expected_depth()), 1e-4f);
  ASSERT_EQ(actual->total_weight().size(), gaussians.size());
  ASSERT_EQ(actual->label_weights().size(), static_cast<std::size_t>(gaussians.size()));
  EXPECT_LE(RelativeDifference(reference->total_weight(), actual->total_weight()), 1e-4f);
  const float weight_scale = reference->total_weight().maxCoeff();
  ASSERT_GT(weight_scale, 0.0f);
  float worst_label_difference = 0.0f;
  const std::vector<std::map<std::uint32_t, float>>& reference_label_weights =
      reference->label_weights();
  const std::vector<std::map<std::uint32_t, float>>& actual_label_weights = actual->label_weights();
  for (std::size_t row = 0; row < actual_label_weights.size(); ++row) {
    std::map<std::uint32_t, float> differences;
    for (const auto& entry : reference_label_weights[row]) {
      differences[entry.first] += entry.second;
    }
    for (const auto& entry : actual_label_weights[row]) {
      differences[entry.first] -= entry.second;
    }
    for (const auto& entry : differences) {
      worst_label_difference = std::max(worst_label_difference, std::abs(entry.second));
    }
  }
  EXPECT_LE(worst_label_difference / weight_scale, 1e-4f);

  EXPECT_TRUE(IsBitIdenticalField(actual->alpha(), split_actual->alpha()));
  EXPECT_TRUE(IsBitIdenticalField(actual->expected_depth(), split_actual->expected_depth()));
  EXPECT_TRUE(IsBitIdenticalField(actual->total_weight(), split_actual->total_weight()));
  EXPECT_EQ(actual->label_weights(), split_actual->label_weights());

  const std::shared_ptr<domain::splat::SplatContributions> depth_only = rasterizer->Contributions(
      gaussians, camera, settings, LabelImage(), domain::splat::SplatContributionRowData());
  ASSERT_NE(depth_only, nullptr);
  EXPECT_TRUE(IsBitIdenticalField(actual->expected_depth(), depth_only->expected_depth()));
  EXPECT_TRUE(depth_only->label_weights().empty());
  EXPECT_THROW(rasterizer->Contributions(gaussians, camera, settings, LabelImage::Zero(3, 3),
                                         domain::splat::SplatContributionRowData()),
               std::invalid_argument);
}

TEST(SplatRasterizerWithVulkan, ForwardGivenDrawsTheGivenSetWhileTrainingParametersAreBound) {
  const std::shared_ptr<SplatRasterizerWithVulkan> vulkan = SharedRasterizer();
  if (vulkan == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(96, 72, 0.9f * 96);
  const RenderSettings settings = test_support::MakeSettings(camera);
  const domain::splat::GaussianSet trained =
      test_support::GenerateOverlappingScene(camera, 400, 3, 17u);
  const domain::splat::GaussianSet given =
      test_support::GenerateOverlappingScene(camera, 250, 3, 29u);
  const RenderedImage expected_given = vulkan->Forward(given, camera, settings)->image();
  const RenderedImage expected_trained = vulkan->Forward(trained, camera, settings)->image();

  std::unique_ptr<core::ports::GaussianParameterUpdater> updater =
      vulkan->CreateGaussianParameterUpdater();
  updater->Load(trained, domain::splat::AdamOptimizerState{});
  ASSERT_TRUE(vulkan->BindResidentParameters(updater.get()));
  const RenderedImage given_image = vulkan->ForwardGiven(given, camera, settings)->image();
  const RenderedImage trained_image = vulkan->Forward(trained, camera, settings)->image();
  EXPECT_TRUE(vulkan->BindResidentParameters(nullptr));

  EXPECT_TRUE(IsBitIdenticalField(given_image.red(), expected_given.red()));
  EXPECT_TRUE(IsBitIdenticalField(given_image.alpha(), expected_given.alpha()));
  EXPECT_TRUE(IsBitIdenticalField(trained_image.red(), expected_trained.red()))
      << "the bound training parameters are back in use";
}

}  // namespace phase::infrastructure::splat
