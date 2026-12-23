#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_OPTIMIZATION_KERNELS_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_OPTIMIZATION_KERNELS_H_

#include <cstddef>
#include <cstdint>
#include <iterator>

#include "infrastructure/vulkan/pipeline/spirv_workgroup_size_calculator.h"
#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

namespace phase::infrastructure::splat {

struct VulkanPhotometricLossConstants {
  std::int32_t rows = 0;
  std::int32_t cols = 0;
  float l1_weight = 0.0f;
  float dssim_weight = 0.0f;
  float l1_gradient_scale = 0.0f;
  float ssim_gradient_scale = 0.0f;
  float c1 = 0.0f;
  float c2 = 0.0f;
  float window[11] = {};
  float l2_weight = 0.0f;
};
static_assert(
    sizeof(VulkanPhotometricLossConstants) == 80,
    "VulkanPhotometricLossConstants must match splat/optimization/photometric_loss.glsl.");

struct VulkanPhotometricTargetConstants {
  std::int32_t source_width = 0;
  std::int32_t source_height = 0;
  std::int32_t rows = 0;
  std::int32_t cols = 0;
  std::uint32_t first_plane = 0;
};
static_assert(sizeof(VulkanPhotometricTargetConstants) == 20,
              "VulkanPhotometricTargetConstants must match "
              "splat/optimization/photometric_target_from_codes.comp.");

struct VulkanPhotometricWeightConstants {
  std::int32_t source_width = 0;
  std::int32_t source_height = 0;
  std::int32_t rows = 0;
  std::int32_t cols = 0;
};
static_assert(sizeof(VulkanPhotometricWeightConstants) == 16,
              "VulkanPhotometricWeightConstants must match "
              "splat/optimization/photometric_loss_weight_from_codes.comp and "
              "splat/optimization/photometric_loss_weighted_gradient.comp.");

struct VulkanGaussianAdamConstants {
  std::uint32_t count = 0;
  std::uint32_t column_count = 0;
  float beta1 = 0.0f;
  float beta2 = 0.0f;
  float one_minus_beta1 = 0.0f;
  float one_minus_beta2 = 0.0f;
  float first_bias_correction = 0.0f;
  float second_bias_correction = 0.0f;
  float epsilon = 0.0f;
  std::uint32_t step = 0;
  std::uint32_t sh_degree_plus_one = 0;
};
static_assert(
    sizeof(VulkanGaussianAdamConstants) == 44,
    "VulkanGaussianAdamConstants must match splat/optimization/gaussian_parameter_update.glsl.");

class SplatOptimizationKernels {
 public:
  static constexpr std::uint32_t kAdamWorkgroupSize_ = 256;
  static constexpr std::uint32_t kImageWorkgroupWidth_ = 16;
  static constexpr std::uint32_t kImageWorkgroupHeight_ = 8;
  static constexpr std::uint32_t kLineWorkgroupSize_ = 64;
  static constexpr std::uint32_t kLossTileCols_ = 32;

  static vulkan::VulkanSpirv MomentsAndSsimTerms() { return Spirv(kMomentsAndSsimTerms_); }
  static vulkan::VulkanSpirv SmoothedGradient() { return Spirv(kSmoothedGradient_); }
  static vulkan::VulkanSpirv TargetFromCodes() { return Spirv(kTargetFromCodes_); }
  static vulkan::VulkanSpirv WeightFromCodes() { return Spirv(kWeightFromCodes_); }
  static vulkan::VulkanSpirv WeightedGradient() { return Spirv(kWeightedGradient_); }
  static vulkan::VulkanSpirv AdamStep() { return Spirv(kAdamStep_); }

 private:
  template <std::size_t kCount>
  static vulkan::VulkanSpirv Spirv(const std::uint32_t (&words)[kCount]) {
    return {words, kCount};
  }

  static constexpr std::uint32_t kMomentsAndSsimTerms_[] = {
#include "infrastructure/splat/shaders/training/optimization/photometric_loss_moments_and_ssim_terms_comp_spirv.inc"
  };
  static constexpr std::uint32_t kSmoothedGradient_[] = {
#include "infrastructure/splat/shaders/training/optimization/photometric_loss_smoothed_gradient_comp_spirv.inc"
  };
  static constexpr std::uint32_t kTargetFromCodes_[] = {
#include "infrastructure/splat/shaders/training/optimization/photometric_target_from_codes_comp_spirv.inc"
  };
  static constexpr std::uint32_t kWeightFromCodes_[] = {
#include "infrastructure/splat/shaders/training/optimization/photometric_loss_weight_from_codes_comp_spirv.inc"
  };
  static constexpr std::uint32_t kWeightedGradient_[] = {
#include "infrastructure/splat/shaders/training/optimization/photometric_loss_weighted_gradient_comp_spirv.inc"
  };
  static constexpr std::uint32_t kAdamStep_[] = {
#include "infrastructure/splat/shaders/training/optimization/gaussian_adam_step_comp_spirv.inc"
  };
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kAdamStep_).Equals(kAdamWorkgroupSize_));
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_OPTIMIZATION_KERNELS_H_
