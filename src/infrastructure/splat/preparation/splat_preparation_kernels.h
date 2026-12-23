#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_KERNELS_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_KERNELS_H_

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/pipeline/spirv_workgroup_size_calculator.h"
#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

namespace phase::infrastructure::splat {
struct VulkanPreprocessingParameters {
  std::int32_t gaussian_count;
  std::int32_t sh_degree;
  std::int32_t sh_column_count;
  std::int32_t image_width;
  std::int32_t image_height;
  std::int32_t tile_size;
  std::int32_t tile_count_x;
  std::int32_t tile_count_y;
  std::int32_t has_smoothing;
  float fx;
  float fy;
  float cx;
  float cy;
  float rotation[9];
  float translation[3];
  float camera_center[3];
  float near_depth;
  float frustum_margin;
  float dilation;
  std::int32_t cull_tiles;
  float min_alpha;
  std::int32_t subgroup_per_gaussian;
  std::int32_t projected_count;
  std::int32_t page_capacity;
  std::int32_t entity_count;
  std::int32_t row_entity_count;
};
static_assert(sizeof(VulkanPreprocessingParameters) == 38 * 4,
              "VulkanPreprocessingParameters must match splat/preparation/project_gaussians.comp.");

struct VulkanScanParameters {
  std::uint32_t count;
  std::uint32_t has_block_offsets;
};
static_assert(sizeof(VulkanScanParameters) == 8, "push constants of the scan kernels");

struct VulkanRadixParameters {
  std::uint32_t count;
  std::uint32_t shift;
  std::uint32_t block_count;
  std::uint32_t count_slot;
};
static_assert(sizeof(VulkanRadixParameters) == 16, "push constants of the radix kernels");

struct VulkanCountParameters {
  std::uint32_t count;
};
static_assert(sizeof(VulkanCountParameters) == 4,
              "push constants of compaction and count_projected_splats");

struct VulkanGatherParameters {
  std::uint32_t count;
  std::uint32_t page_capacity;
};
static_assert(sizeof(VulkanGatherParameters) == 8, "push constants of gather_sorted_splats");

struct VulkanTileParameters {
  std::uint32_t splat_count;
  std::uint32_t entry_count;
  std::uint32_t tile_count;
  std::int32_t tile_count_x;
  std::int32_t tile_size;
  std::int32_t cull_tiles;
  float min_alpha;
  std::int32_t band_row_begin;
  std::int32_t band_row_end;
  std::int32_t subgroup_per_splat;
};
static_assert(sizeof(VulkanTileParameters) == 40, "push constants of the tile kernels");

class SplatPreparationKernels {
 public:
  static constexpr std::uint32_t kThreadgroupSize_ = 256;
  static constexpr std::uint32_t kBlockSize_ = 1024;
  static constexpr std::uint32_t kRadixBits_ = 8;
  static constexpr std::uint32_t kRadixBinCount_ = 256;
  static constexpr std::uint32_t kVisibleCountSlot_ = 0;
  static constexpr std::uint32_t kEntryCountSlot_ = 1;
  static constexpr std::size_t kDeviceCountBytes_ = 4 * sizeof(std::uint32_t);

  static vulkan::VulkanSpirv ProjectGaussians() { return Spirv(kProjectGaussians_); }
  static vulkan::VulkanSpirv ScanReduceBlocks() { return Spirv(kScanReduceBlocks_); }
  static vulkan::VulkanSpirv ScanBlocks() { return Spirv(kScanBlocks_); }
  static vulkan::VulkanSpirv CompactVisibleSplats() { return Spirv(kCompactVisibleSplats_); }
  static vulkan::VulkanSpirv CountProjectedSplats() { return Spirv(kCountProjectedSplats_); }
  static vulkan::VulkanSpirv RadixHistogram() { return Spirv(kRadixHistogram_); }
  static vulkan::VulkanSpirv RadixScatter() { return Spirv(kRadixScatter_); }
  static vulkan::VulkanSpirv GatherSortedSplats() { return Spirv(kGatherSortedSplats_); }
  static vulkan::VulkanSpirv GenerateTileEntries() { return Spirv(kGenerateTileEntries_); }
  static vulkan::VulkanSpirv GatherTileEntrySplats() { return Spirv(kGatherTileEntrySplats_); }
  static vulkan::VulkanSpirv CountTileRowEntries() { return Spirv(kCountTileRowEntries_); }
  static vulkan::VulkanSpirv CountBandTileEntries() { return Spirv(kCountBandTileEntries_); }
  static vulkan::VulkanSpirv CalculateTileOffsets() { return Spirv(kCalculateTileOffsets_); }

  static vulkan::VulkanComputeKernelDescription GroupDescription(
      const char* name, vulkan::VulkanSpirv spirv, std::vector<std::uint32_t> bindings,
      std::uint32_t push_constant_bytes) {
    vulkan::VulkanComputeKernelDescription description;
    description.set_name(name);
    description.set_spirv(spirv);
    description.set_buffer_bindings(std::move(bindings));
    description.set_push_constant_bytes(push_constant_bytes);
    return description;
  }

  static vulkan::VulkanComputeKernelDescription ThreadDescription(
      const char* name, vulkan::VulkanSpirv spirv, std::vector<std::uint32_t> bindings,
      std::uint32_t push_constant_bytes) {
    vulkan::VulkanComputeKernelDescription description =
        GroupDescription(name, spirv, std::move(bindings), push_constant_bytes);
    description.set_specialization_constants({kThreadgroupSize_});
    return description;
  }

 private:
  template <std::size_t kCount>
  static vulkan::VulkanSpirv Spirv(const std::uint32_t (&words)[kCount]) {
    return {words, kCount};
  }

  static constexpr std::uint32_t kProjectGaussians_[] = {
#include "infrastructure/splat/shaders/preparation/project_gaussians_comp_spirv.inc"
  };
  static constexpr std::uint32_t kScanReduceBlocks_[] = {
#include "infrastructure/splat/shaders/preparation/scan_reduce_blocks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kScanBlocks_[] = {
#include "infrastructure/splat/shaders/preparation/scan_blocks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCompactVisibleSplats_[] = {
#include "infrastructure/splat/shaders/preparation/compact_visible_splats_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCountProjectedSplats_[] = {
#include "infrastructure/splat/shaders/preparation/count_projected_splats_comp_spirv.inc"
  };
  static constexpr std::uint32_t kRadixHistogram_[] = {
#include "infrastructure/splat/shaders/preparation/radix_histogram_comp_spirv.inc"
  };
  static constexpr std::uint32_t kRadixScatter_[] = {
#include "infrastructure/splat/shaders/preparation/radix_scatter_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGatherSortedSplats_[] = {
#include "infrastructure/splat/shaders/preparation/gather_sorted_splats_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGatherTileEntrySplats_[] = {
#include "infrastructure/splat/shaders/preparation/gather_tile_entry_splats_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGenerateTileEntries_[] = {
#include "infrastructure/splat/shaders/preparation/generate_tile_entries_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCountTileRowEntries_[] = {
#include "infrastructure/splat/shaders/preparation/count_tile_row_entries_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCountBandTileEntries_[] = {
#include "infrastructure/splat/shaders/preparation/count_band_tile_entries_comp_spirv.inc"
  };
  static constexpr std::uint32_t kCalculateTileOffsets_[] = {
#include "infrastructure/splat/shaders/preparation/calculate_tile_offsets_comp_spirv.inc"
  };
  static_assert(
      vulkan::SpirvWorkgroupSizeCalculator::Run(kProjectGaussians_).Equals(kThreadgroupSize_));
  static_assert(
      vulkan::SpirvWorkgroupSizeCalculator::Run(kScanReduceBlocks_).Equals(kThreadgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kScanBlocks_).Equals(kThreadgroupSize_));
  static_assert(
      vulkan::SpirvWorkgroupSizeCalculator::Run(kCountProjectedSplats_).Equals(kThreadgroupSize_));
  static_assert(
      vulkan::SpirvWorkgroupSizeCalculator::Run(kRadixHistogram_).Equals(kThreadgroupSize_));
  static_assert(
      vulkan::SpirvWorkgroupSizeCalculator::Run(kRadixScatter_).Equals(kThreadgroupSize_));
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_KERNELS_H_
