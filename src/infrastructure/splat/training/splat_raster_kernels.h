#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_KERNELS_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_KERNELS_H_

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "infrastructure/splat/preparation/splat_gpu_types.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/pipeline/spirv_workgroup_size_calculator.h"
#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

namespace phase::infrastructure::splat {

struct VulkanCompositingRowsPushConstants {
  GpuCompositingParameters parameters;
  std::int32_t tile_row_begin;
  std::int32_t tile_row_end;
};
static_assert(offsetof(VulkanCompositingRowsPushConstants, tile_row_begin) == 44,
              "composite_splats_per_tile_rows push constants");
static_assert(sizeof(VulkanCompositingRowsPushConstants) == 52,
              "composite_splats_per_tile_rows push constants");

struct VulkanContributionPushConstants {
  GpuCompositingParameters parameters;
  std::int32_t tile_row_begin;
  std::int32_t tile_row_end;
  std::int32_t label_slot_begin;
  std::int32_t label_slot_end;
  std::int32_t has_ray_frames;
  float ray_fx;
  float ray_fy;
  float ray_cx;
  float ray_cy;
  std::int32_t has_row_labels;
};
static_assert(offsetof(VulkanContributionPushConstants, label_slot_begin) == 52,
              "composite_splat_contributions push constants");
static_assert(offsetof(VulkanContributionPushConstants, has_ray_frames) == 60,
              "composite_splat_contributions push constants");
static_assert(offsetof(VulkanContributionPushConstants, ray_cy) == 76,
              "composite_splat_contributions push constants");
static_assert(offsetof(VulkanContributionPushConstants, has_row_labels) == 80,
              "composite_splat_contributions push constants");
static_assert(sizeof(VulkanContributionPushConstants) == 84,
              "composite_splat_contributions push constants");

struct VulkanBackwardTilePushConstants {
  GpuCompositingParameters parameters;
  std::int32_t band_row_begin;
  std::int32_t band_row_end;
};
static_assert(offsetof(VulkanBackwardTilePushConstants, band_row_begin) == 44,
              "calculate_splat_backward_checkpoints push constants");
static_assert(sizeof(VulkanBackwardTilePushConstants) == 52,
              "calculate_splat_backward_checkpoints push constants");

struct VulkanPerChunkBackwardPushConstants {
  GpuCompositingParameters parameters;
  std::int32_t band_row_begin;
  std::int32_t band_row_end;
  std::int32_t band_tile_count;
};
static_assert(offsetof(VulkanPerChunkBackwardPushConstants, band_tile_count) == 52,
              "compute_splat_tile_entry_gradients_per_chunk push constants");
static_assert(sizeof(VulkanPerChunkBackwardPushConstants) == 56,
              "compute_splat_tile_entry_gradients_per_chunk push constants");

struct VulkanBackwardChunkCountPushConstants {
  std::int32_t band_tile_count;
  std::int32_t first_tile;
  std::int32_t max_groups_x;
  std::int32_t chunks_per_group;
};
static_assert(sizeof(VulkanBackwardChunkCountPushConstants) == 16,
              "count_backward_chunks push constants");

struct VulkanBandAccumulatePushConstants {
  GpuCompositingParameters parameters;
  std::int32_t band_row_begin;
  std::int32_t band_row_end;
  std::int32_t is_first;
  std::int32_t entry_count;
};
static_assert(offsetof(VulkanBandAccumulatePushConstants, is_first) == 52,
              "accumulate_splat_screen_gradients_in_band push constants");
static_assert(offsetof(VulkanBandAccumulatePushConstants, entry_count) == 56,
              "accumulate_splat_screen_gradients_in_band push constants");
static_assert(sizeof(VulkanBandAccumulatePushConstants) == 60,
              "accumulate_splat_screen_gradients_in_band push constants");

struct VulkanSplatParameterGradientParameters {
  std::int32_t gaussian_count = 0;
  std::int32_t splat_count = 0;
  std::int32_t sh_degree = 0;
  std::int32_t sh_column_count = 0;
  std::int32_t image_width = 0;
  std::int32_t image_height = 0;
  std::int32_t has_smoothing = 0;
  float fx = 0.0f;
  float fy = 0.0f;
  float cx = 0.0f;
  float cy = 0.0f;
  float frustum_margin = 0.0f;
  float dilation = 0.0f;
  float rotation[9] = {};
  float translation[3] = {};
  float camera_center[3] = {};
};
static_assert(sizeof(VulkanSplatParameterGradientParameters) == 112,
              "calculate_splat_parameter_gradients push constants");
static_assert(offsetof(VulkanSplatParameterGradientParameters, rotation) == 52,
              "calculate_splat_parameter_gradients push constants");
static_assert(offsetof(VulkanSplatParameterGradientParameters, camera_center) == 100,
              "calculate_splat_parameter_gradients push constants");

struct VulkanScatterSlotsPushConstants {
  std::int32_t splat_count;
};
static_assert(sizeof(VulkanScatterSlotsPushConstants) == 4, "scatter_sorted_slots push constants");

class SplatRasterKernels {
 public:
  static constexpr std::uint32_t kImageWorkgroupSize_ = 16;
  static constexpr std::uint32_t kLineWorkgroupSize_ = 64;
  static constexpr std::uint32_t kParameterWorkgroupSize_ = 256;
  static constexpr int kBackwardTileSize_ = 16;
  static constexpr int kBackwardChunk_ = 32;
  static constexpr int kBackwardTilePixels_ = kBackwardTileSize_ * kBackwardTileSize_;
  static constexpr std::uint32_t kChunkSubgroupSize_ = 32;
  static constexpr std::uint32_t kSubgroupChunksPerGroup_ = 2;

  static vulkan::VulkanSpirv AccumulateSplatScreenGradientsInBand() {
    return Spirv(kAccumulateSplatScreenGradientsInBand_);
  }
  static vulkan::VulkanSpirv CalculateSplatBackwardCheckpoints() {
    return Spirv(kCalculateSplatBackwardCheckpoints_);
  }
  static vulkan::VulkanSpirv CalculateSplatParameterGradients() {
    return Spirv(kCalculateSplatParameterGradients_);
  }
  static vulkan::VulkanSpirv CompositeSplatContributions() {
    return Spirv(kCompositeSplatContributions_);
  }
  static vulkan::VulkanSpirv CompositeSplatsPerTileRows() {
    return Spirv(kCompositeSplatsPerTileRows_);
  }
  static vulkan::VulkanSpirv CompositeSplatsWithBackwardCheckpoints() {
    return Spirv(kCompositeSplatsWithBackwardCheckpoints_);
  }
  static vulkan::VulkanSpirv CountBackwardChunks() { return Spirv(kCountBackwardChunks_); }
  static vulkan::VulkanSpirv ComputeSplatTileEntryGradientsPerChunkSubgroup() {
    return Spirv(kComputeSplatTileEntryGradientsPerChunkSubgroup_);
  }
  static vulkan::VulkanSpirv ComputeSplatTileEntryGradientsAndRemovalCostsPerChunkSubgroup() {
    return Spirv(kComputeSplatTileEntryGradientsAndRemovalCostsPerChunkSubgroup_);
  }
  static vulkan::VulkanSpirv ScatterSortedSlots() { return Spirv(kScatterSortedSlots_); }

  static vulkan::VulkanComputeKernelDescription Description(const char* name,
                                                            vulkan::VulkanSpirv spirv,
                                                            std::vector<std::uint32_t> bindings,
                                                            std::uint32_t push_constant_bytes,
                                                            std::vector<std::uint32_t> workgroup) {
    vulkan::VulkanComputeKernelDescription description;
    description.set_name(name);
    description.set_spirv(spirv);
    description.set_buffer_bindings(std::move(bindings));
    description.set_push_constant_bytes(push_constant_bytes);
    description.set_specialization_constants(std::move(workgroup));
    return description;
  }

 private:
  template <std::size_t kCount>
  static vulkan::VulkanSpirv Spirv(const std::uint32_t (&words)[kCount]) {
    return {words, kCount};
  }

  static constexpr std::uint32_t kAccumulateSplatScreenGradientsInBand_[] = {
#include "infrastructure/splat/shaders/training/raster/accumulate_splat_screen_gradients_in_band_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCalculateSplatBackwardCheckpoints_[] = {
#include "infrastructure/splat/shaders/training/raster/calculate_splat_backward_checkpoints_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCalculateSplatParameterGradients_[] = {
#include "infrastructure/splat/shaders/training/raster/calculate_splat_parameter_gradients_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCompositeSplatContributions_[] = {
#include "infrastructure/splat/shaders/training/raster/composite_splat_contributions_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCompositeSplatsPerTileRows_[] = {
#include "infrastructure/splat/shaders/training/raster/composite_splats_per_tile_rows_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCompositeSplatsWithBackwardCheckpoints_[] = {
#include "infrastructure/splat/shaders/training/raster/composite_splats_with_backward_checkpoints_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCountBackwardChunks_[] = {
#include "infrastructure/splat/shaders/training/raster/count_backward_chunks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kComputeSplatTileEntryGradientsPerChunkSubgroup_[] = {
#include "infrastructure/splat/shaders/training/raster/compute_splat_tile_entry_gradients_per_chunk_subgroup_comp_spirv.inc"
  };
  static constexpr std::uint32_t kComputeSplatTileEntryGradientsAndRemovalCostsPerChunkSubgroup_[] =
      {
#include "infrastructure/splat/shaders/training/raster/compute_splat_tile_entry_gradients_and_removal_costs_per_chunk_subgroup_comp_spirv.inc"
  };
  static constexpr std::uint32_t kScatterSortedSlots_[] = {
#include "infrastructure/splat/shaders/training/raster/scatter_sorted_slots_comp_spirv.inc"
  };
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kCompositeSplatsWithBackwardCheckpoints_)
                    .Equals(kImageWorkgroupSize_, kImageWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kCalculateSplatParameterGradients_)
                    .Equals(kParameterWorkgroupSize_));
  static_assert(
      vulkan::SpirvWorkgroupSizeCalculator::Run(kComputeSplatTileEntryGradientsPerChunkSubgroup_)
          .Equals(kChunkSubgroupSize_ * kSubgroupChunksPerGroup_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(
                    kComputeSplatTileEntryGradientsAndRemovalCostsPerChunkSubgroup_)
                    .Equals(kChunkSubgroupSize_ * kSubgroupChunksPerGroup_));
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTER_KERNELS_H_
