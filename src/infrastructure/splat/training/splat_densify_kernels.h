#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_DENSIFY_KERNELS_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_DENSIFY_KERNELS_H_

#include <cstddef>
#include <cstdint>

#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

namespace phase::infrastructure::splat {
struct VulkanDensifyAccumulateConstants {
  std::uint32_t count = 0;
  float half_width = 0.0f;
  float half_height = 0.0f;
  std::uint32_t entry_capacity = 0;
};
static_assert(sizeof(VulkanDensifyAccumulateConstants) == 16,
              "Must match splat/densify/accumulate_densify_gradients.comp.");

struct VulkanRemovalCostAccumulateConstants {
  std::uint32_t count = 0;
  std::uint32_t splat_count = 0;
  std::uint32_t entry_count = 0;
  std::uint32_t is_first_band = 0;
};
static_assert(sizeof(VulkanRemovalCostAccumulateConstants) == 16,
              "Must match splat/densify/accumulate_removal_costs.comp.");

struct VulkanStructureFieldConstants {
  std::uint32_t mode = 0;
  std::int32_t rows = 0;
  std::int32_t cols = 0;
  std::uint32_t source_plane = 0;
  std::uint32_t auxiliary_plane = 0;
  std::uint32_t destination_plane = 0;
  std::uint32_t channels = 0;
  std::int32_t radius = 0;
  float sigma = 0.0f;
  float gamma = 0.0f;
  float frequency_squared = 0.0f;
  float min_energy = 0.0f;
};
static_assert(sizeof(VulkanStructureFieldConstants) == 48,
              "Must match splat/densify/structure_field.comp.");

struct VulkanStructureScoreConstants {
  std::uint32_t count = 0;
  std::int32_t rows = 0;
  std::int32_t cols = 0;
  std::uint32_t field_plane = 0;
  float fx = 0.0f;
  float fy = 0.0f;
  float cx = 0.0f;
  float cy = 0.0f;
  float rotation[9] = {};
  float translation[3] = {};
  float min_opacity = 0.0f;
  float gradient_threshold = 0.0f;
  std::uint32_t seed = 0;
};
static_assert(sizeof(VulkanStructureScoreConstants) == 92,
              "Must match splat/densify/score_structure.comp.");

struct VulkanDensifyDecideConstants {
  std::uint32_t count = 0;
  std::uint32_t is_structure_tick = 0;
  float gradient_threshold = 0.0f;
  float structure_gradient_threshold = 0.0f;
  float split_ratio = 0.0f;
  float prune_ratio = 0.0f;
  float split_power = 0.0f;
  std::uint32_t max_split_factor = 1;
  float min_opacity = 0.0f;
  float dense_scale = 0.0f;
  float big_scale = 0.0f;
  float accept_probability = 1.0f;
  std::uint32_t seed = 0;
  std::uint32_t prunes_by_removal_cost = 0;
  float removal_cost_threshold = 0.0f;
};
static_assert(sizeof(VulkanDensifyDecideConstants) == 60,
              "Must match splat/densify/densify_decide.comp.");

struct VulkanDensifyScanConstants {
  std::uint32_t mode = 0;
  std::uint32_t count = 0;
  std::uint32_t block_count = 0;
};
static_assert(sizeof(VulkanDensifyScanConstants) == 12,
              "Must match splat/densify/densify_scan.comp.");

struct VulkanDensifyWriteConstants {
  std::uint32_t count = 0;
  std::uint32_t next_count = 0;
  std::uint32_t column_count = 0;
  std::uint32_t is_structure_tick = 0;
  float scale_power = 1.0f;
  float split_shrink = 1.6f;
  float opacity_cap_logit = 0.0f;
  std::uint32_t seed = 0;
};
static_assert(sizeof(VulkanDensifyWriteConstants) == 32,
              "Must match splat/densify/densify_write.comp.");

struct VulkanSmoothingVarianceConstants {
  std::uint32_t count = 0;
  std::uint32_t camera_count = 0;
  float variance_scale = 0.0f;
  float screen_margin = 0.0f;
  float near_depth = 0.0f;
};
static_assert(sizeof(VulkanSmoothingVarianceConstants) == 20,
              "Must match splat/densify/calculate_smoothing_variances.comp.");

struct VulkanOpacityResetConstants {
  std::uint32_t count = 0;
  float decay = 1.0f;
};
static_assert(sizeof(VulkanOpacityResetConstants) == 8,
              "Must match splat/densify/densify_opacity_reset.comp.");

class SplatDensifyKernels {
 public:
  static constexpr std::uint32_t kLineWorkgroupSize_ = 256;
  static constexpr std::uint32_t kImageWorkgroupWidth_ = 16;
  static constexpr std::uint32_t kImageWorkgroupHeight_ = 8;
  static constexpr std::uint32_t kScanBlockSize_ = 1024;
  static constexpr std::size_t kDensifyColumns_ = 11;
  static constexpr std::size_t kRemovalCostColumn_ = 8;
  static constexpr std::size_t kRemovalViewColumn_ = 9;
  static constexpr std::size_t kSmoothingVarianceColumn_ = 10;
  static constexpr std::size_t kSmoothingCameraFloats_ = 18;

  static vulkan::VulkanSpirv AccumulateGradients() { return Spirv(kAccumulateGradients_); }
  static vulkan::VulkanSpirv AccumulateRemovalCosts() { return Spirv(kAccumulateRemovalCosts_); }
  static vulkan::VulkanSpirv StructureField() { return Spirv(kStructureField_); }
  static vulkan::VulkanSpirv ScoreStructure() { return Spirv(kScoreStructure_); }
  static vulkan::VulkanSpirv Decide() { return Spirv(kDecide_); }
  static vulkan::VulkanSpirv Scan() { return Spirv(kScan_); }
  static vulkan::VulkanSpirv Write() { return Spirv(kWrite_); }
  static vulkan::VulkanSpirv OpacityReset() { return Spirv(kOpacityReset_); }
  static vulkan::VulkanSpirv SmoothingVariances() { return Spirv(kSmoothingVariances_); }

 private:
  template <std::size_t kCount>
  static vulkan::VulkanSpirv Spirv(const std::uint32_t (&words)[kCount]) {
    return {words, kCount};
  }

  static constexpr std::uint32_t kAccumulateGradients_[] = {
#include "infrastructure/splat/shaders/training/densify/accumulate_densify_gradients_comp_spirv.inc"
  };
  static constexpr std::uint32_t kAccumulateRemovalCosts_[] = {
#include "infrastructure/splat/shaders/training/densify/accumulate_removal_costs_comp_spirv.inc"
  };
  static constexpr std::uint32_t kStructureField_[] = {
#include "infrastructure/splat/shaders/training/densify/structure_field_comp_spirv.inc"
  };
  static constexpr std::uint32_t kScoreStructure_[] = {
#include "infrastructure/splat/shaders/training/densify/score_structure_comp_spirv.inc"
  };
  static constexpr std::uint32_t kDecide_[] = {
#include "infrastructure/splat/shaders/training/densify/densify_decide_comp_spirv.inc"
  };
  static constexpr std::uint32_t kScan_[] = {
#include "infrastructure/splat/shaders/training/densify/densify_scan_comp_spirv.inc"
  };
  static constexpr std::uint32_t kWrite_[] = {
#include "infrastructure/splat/shaders/training/densify/densify_write_comp_spirv.inc"
  };
  static constexpr std::uint32_t kOpacityReset_[] = {
#include "infrastructure/splat/shaders/training/densify/densify_opacity_reset_comp_spirv.inc"
  };
  static constexpr std::uint32_t kSmoothingVariances_[] = {
#include "infrastructure/splat/shaders/training/densify/calculate_smoothing_variances_comp_spirv.inc"
  };
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_DENSIFY_KERNELS_H_
