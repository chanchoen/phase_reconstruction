#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_PASS_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_PASS_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_depth_order_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_device_preparation_timings.h"
#include "infrastructure/splat/preparation/splat_entity_gpu_types.h"
#include "infrastructure/splat/preparation/splat_gaussian_uploader_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_gpu_types.h"
#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_presentation_scene_generator.h"
#include "infrastructure/splat/preparation/splat_projected_frame.h"
#include "infrastructure/splat/preparation/splat_projection_parameter_calculator.h"
#include "infrastructure/splat/preparation/splat_projection_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_radix_sorter_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_sort_buffers.h"
#include "infrastructure/splat/preparation/splat_tile_binning_calculator.h"
#include "infrastructure/splat/preparation/splat_tile_binning_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {
class SplatPreparationPassWithVulkan {
 public:
  static constexpr std::size_t kSortBytesPerEntry_ = 6 * sizeof(std::uint32_t);
  static constexpr std::size_t kTileEntryBudgetBytes_ = std::size_t{512} << 20;

  SplatPreparationPassWithVulkan(vulkan::VulkanDevice& device, std::size_t entry_capacity);
  ~SplatPreparationPassWithVulkan();
  SplatPreparationPassWithVulkan(const SplatPreparationPassWithVulkan&) = delete;
  SplatPreparationPassWithVulkan& operator=(const SplatPreparationPassWithVulkan&) = delete;

  void UploadGaussians(const domain::splat::GaussianSet& gaussians);
  void UploadGaussians(const SplatPresentationScene& scene);
  void UseGaussians(const VulkanResidentGaussians& resident);

  void ReserveGaussianRows(int row_count, int sh_degree);
  void UploadGaussianRows(
      const std::vector<std::pair<int, const domain::splat::GaussianSet*>>& pages, int row_stride);
  void SetDrawnPages(std::vector<std::uint32_t> pages, int page_capacity,
                     std::vector<float> fades = {});
  void DrawAllRows();
  void SetEntityTable(const vulkan::VulkanBuffer* row_entities, int row_entity_count,
                      std::vector<GpuSplatEntity> entities);
  int gaussian_count() const;

  void set_tile_culling(bool is_enabled);
  std::size_t entry_capacity() const;

  void Run(const domain::frame::PinholeCamera& camera,
           const domain::splat::RenderSettings& settings);
  void Submit(const domain::frame::PinholeCamera& camera,
              const domain::splat::RenderSettings& settings);
  void Record(vulkan::VulkanComputeRecording& recording, const domain::frame::PinholeCamera& camera,
              const domain::splat::RenderSettings& settings);
  void RecordCountReadback(vulkan::VulkanComputeRecording& recording);
  SplatProjectionCounts ReadDeviceCounts();
  bool ExceedsEntryCapacity(const SplatProjectionCounts& counts) const;
  void BinInBands(const SplatProjectionCounts& counts);

  const SplatDevicePreparationTimings& last_timings() const;

  const VulkanSplatDeviceFrame& device_frame() const;

  void ReleaseBuffers();

  int band_count() const;
  std::pair<int, int> band_rows(int band) const;
  std::size_t band_entry_count(int band) const;
  int current_band() const;
  void BinBand(int band);

 private:
  static constexpr int kDepthKeyBits_ = 32;

  static vulkan::VulkanDevice& RequireThreadgroupSize(vulkan::VulkanDevice& device);
  static std::size_t RequireEntryCapacity(std::size_t entry_capacity);
  static void RequireIndexableTileEntries(std::size_t entry_count);

  void UploadParts(const std::vector<const domain::splat::GaussianSet*>& parts,
                   const std::vector<int>& first_indices);
  void WaitForSort() const;
  std::size_t projected_row_count() const;

  std::size_t CalculateProjectionGroupCount(std::size_t count) const;
  void RequireDispatchableGroups(std::size_t group_count) const;
  SplatProjectionRequest CalculateProjectionRequest(const domain::frame::PinholeCamera& camera,
                                                    const domain::splat::RenderSettings& settings,
                                                    const SplatTileGrid& tile_grid,
                                                    std::size_t group_count) const;
  static SplatProjectedFrame CalculateProjectedFrame(const SplatTileGrid& tile_grid,
                                                     const SplatProjectionRequest& request,
                                                     std::size_t visible_count,
                                                     std::size_t entry_count);
  SplatProjectionRequest StartFrame(const domain::frame::PinholeCamera& camera,
                                    const domain::splat::RenderSettings& settings,
                                    SplatTileGrid* tile_grid);

  SplatSortBuffers AcquireSortOutputs(const SplatProjectedFrame& projected, std::size_t pair_count);
  void AcquireSortInputs(const SplatProjectedFrame& projected, std::size_t pair_count,
                         SplatSortBuffers* buffers);
  int RecordWholeFrameSort(vulkan::VulkanComputeRecording& recording,
                           const SplatProjectedFrame& projected, const SplatSortBuffers& buffers,
                           const VulkanTileParameters& parameters);
  void RecordDepthOrder(vulkan::VulkanComputeRecording& recording,
                        const SplatProjectedFrame& projected, const SplatSortBuffers& buffers);
  int RecordTileLists(vulkan::VulkanComputeRecording& recording,
                      const vulkan::VulkanBuffer& sorted_splats,
                      const vulkan::VulkanBuffer& entry_offsets,
                      const VulkanTileParameters& parameters, std::size_t tile_count);
  std::vector<std::uint32_t> ReadRowCounts(const SplatProjectedFrame& banded);
  void StoreSortedFrame(const SplatProjectedFrame& projected, const SplatSortBuffers& buffers,
                        int result_buffer);
  static VulkanTileParameters CalculateWholeFrameTileParameters(
      const SplatProjectedFrame& projected);
  static std::size_t CalculateRowCountBytes(const SplatProjectedFrame& projected);

  void RequireBand(int band) const;
  SplatSortBuffers AcquireBandBuffers(std::size_t splat_count);
  int RecordBand(vulkan::VulkanComputeRecording& recording, const SplatSortBuffers& buffers,
                 const VulkanTileParameters& parameters);
  void StoreBandFrame(const SplatSortBuffers& buffers, int result_buffer, std::size_t entry_count,
                      std::pair<int, int> rows);

  vulkan::VulkanDevice& device_;
  std::size_t entry_capacity_;
  SplatProjectionPassWithVulkan projection_;
  SplatRadixSorterWithVulkan sorter_;
  SplatDepthOrderPassWithVulkan depth_order_;
  SplatTileBinningPassWithVulkan tile_binning_;
  SplatGaussianUploaderWithVulkan uploader_;
  std::unique_ptr<SplatPreparationResourcesWithVulkan> resources_;
  mutable VulkanSplatDeviceFrame frame_;
  SplatProjectedFrame recorded_;
  SplatProjectedFrame banded_;
  bool is_tile_culling_ = false;
  SplatTileBands bands_;
  int current_band_ = -1;
  mutable SplatDevicePreparationTimings last_timings_;
  std::vector<std::uint32_t> drawn_pages_;
  std::vector<float> drawn_page_fades_;
  int page_capacity_ = 0;
  const vulkan::VulkanBuffer* row_entities_ = nullptr;
  int row_entity_count_ = 0;
  std::vector<GpuSplatEntity> entities_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_PREPARATION_PASS_WITH_VULKAN_H_
