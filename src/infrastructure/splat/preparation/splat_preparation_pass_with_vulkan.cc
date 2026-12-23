#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"

#include <algorithm>
#include <chrono>
#include <limits>
#include <stdexcept>

#include "infrastructure/splat/preparation/splat_projection_parameter_calculator.h"

namespace phase::infrastructure::splat {
SplatPreparationPassWithVulkan::SplatPreparationPassWithVulkan(vulkan::VulkanDevice& device,
                                                               std::size_t entry_capacity)
    : device_(RequireThreadgroupSize(device)),
      entry_capacity_(RequireEntryCapacity(entry_capacity)),
      projection_(device_),
      sorter_(device_),
      depth_order_(device_),
      tile_binning_(device_),
      uploader_(device_),
      resources_(std::make_unique<SplatPreparationResourcesWithVulkan>(device_)) {}

vulkan::VulkanDevice& SplatPreparationPassWithVulkan::RequireThreadgroupSize(
    vulkan::VulkanDevice& device) {
  const VkPhysicalDeviceLimits& limits = device.handles().limits();
  if (limits.maxComputeWorkGroupInvocations < SplatPreparationKernels::kThreadgroupSize_ ||
      limits.maxComputeWorkGroupSize[0] < SplatPreparationKernels::kThreadgroupSize_) {
    throw std::runtime_error("The Vulkan splat preparation needs 256-invocation workgroups.");
  }
  return device;
}

std::size_t SplatPreparationPassWithVulkan::RequireEntryCapacity(std::size_t entry_capacity) {
  if (entry_capacity == 0 ||
      entry_capacity > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max())) {
    throw std::invalid_argument(
        "The splat preparation needs an entry capacity that 32-bit tile lists index.");
  }
  return entry_capacity;
}

SplatPreparationPassWithVulkan::~SplatPreparationPassWithVulkan() {
  try {
    WaitForSort();
  } catch (...) {}
}

void SplatPreparationPassWithVulkan::UploadGaussians(const domain::splat::GaussianSet& gaussians) {
  UploadParts({&gaussians}, {0});
}

void SplatPreparationPassWithVulkan::UploadGaussians(const SplatPresentationScene& scene) {
  if (scene.first_indices().size() != scene.parts().size()) {
    throw std::invalid_argument("Gaussian set has inconsistent field shapes.");
  }
  std::vector<const domain::splat::GaussianSet*> parts;
  parts.reserve(scene.parts().size());
  for (const auto& part : scene.parts()) {
    parts.push_back(&part);
  }
  UploadParts(parts, scene.first_indices());
}

void SplatPreparationPassWithVulkan::UploadParts(
    const std::vector<const domain::splat::GaussianSet*>& parts,
    const std::vector<int>& first_indices) {
  WaitForSort();
  uploader_.UploadParts(*resources_, parts, first_indices);
  DrawAllRows();
}

void SplatPreparationPassWithVulkan::ReserveGaussianRows(int row_count, int sh_degree) {
  SplatGaussianUploaderWithVulkan::ValidateReservation(row_count, sh_degree);
  WaitForSort();
  uploader_.ReserveRows(*resources_, row_count, sh_degree);
  DrawAllRows();
}

void SplatPreparationPassWithVulkan::UploadGaussianRows(
    const std::vector<std::pair<int, const domain::splat::GaussianSet*>>& pages, int row_stride) {
  uploader_.ValidatePages(pages, row_stride);
  if (pages.empty()) {
    return;
  }
  WaitForSort();
  uploader_.UploadPages(*resources_, pages, row_stride);
}

void SplatPreparationPassWithVulkan::SetDrawnPages(std::vector<std::uint32_t> pages,
                                                   int page_capacity, std::vector<float> fades) {
  const std::size_t row_count = static_cast<std::size_t>(uploader_.gaussian_count());
  if (fades.empty()) {
    fades.assign(pages.size(), 1.0f);
  }
  if (fades.size() != pages.size()) {
    throw std::invalid_argument("Every drawn page needs a fade.");
  }
  for (const std::uint32_t page : pages) {
    if (page_capacity <= 0 ||
        (static_cast<std::size_t>(page) + 1) * static_cast<std::size_t>(page_capacity) >
            row_count) {
      throw std::invalid_argument("A drawn page lies outside the reserved Gaussian rows.");
    }
  }
  drawn_pages_ = std::move(pages);
  drawn_page_fades_ = std::move(fades);
  page_capacity_ = page_capacity;
}

void SplatPreparationPassWithVulkan::DrawAllRows() {
  drawn_pages_.clear();
  drawn_page_fades_.clear();
  page_capacity_ = 0;
}

void SplatPreparationPassWithVulkan::SetEntityTable(const vulkan::VulkanBuffer* row_entities,
                                                    int row_entity_count,
                                                    std::vector<GpuSplatEntity> entities) {
  if (row_entity_count < 0 || (row_entities == nullptr && !entities.empty())) {
    throw std::invalid_argument("An entity table needs the entity id of each row.");
  }
  row_entities_ = entities.empty() ? nullptr : row_entities;
  row_entity_count_ = entities.empty() ? 0 : row_entity_count;
  entities_ = std::move(entities);
}

std::size_t SplatPreparationPassWithVulkan::projected_row_count() const {
  if (page_capacity_ <= 0) {
    return static_cast<std::size_t>(uploader_.gaussian_count());
  }
  return drawn_pages_.size() * static_cast<std::size_t>(page_capacity_);
}

void SplatPreparationPassWithVulkan::UseGaussians(const VulkanResidentGaussians& resident) {
  SplatGaussianUploaderWithVulkan::ValidateResident(resident);
  WaitForSort();
  uploader_.UseResident(resident);
  DrawAllRows();
}

void SplatPreparationPassWithVulkan::Run(const domain::frame::PinholeCamera& camera,
                                         const domain::splat::RenderSettings& settings) {
  {
    vulkan::VulkanComputeRecording recording(device_, resources_->frames(), resources_->uploads());
    Record(recording, camera, settings);
    RecordCountReadback(recording);
    recording.SubmitAndWait();
  }
  const SplatProjectionCounts counts = ReadDeviceCounts();
  if (ExceedsEntryCapacity(counts)) {
    BinInBands(counts);
  }
}

void SplatPreparationPassWithVulkan::Submit(const domain::frame::PinholeCamera& camera,
                                            const domain::splat::RenderSettings& settings) {
  const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
  vulkan::VulkanComputeRecording recording(device_, resources_->frames(), resources_->uploads());
  Record(recording, camera, settings);
  RecordCountReadback(recording);
  resources_->TrackSubmission(recording.Submit(), start);
}

void SplatPreparationPassWithVulkan::WaitForSort() const {
  if (!resources_->has_submission()) {
    return;
  }
  try {
    resources_->WaitForSubmission();
  } catch (...) {
    frame_ = VulkanSplatDeviceFrame{};
    throw;
  }
  last_timings_.set_sort_milliseconds(resources_->ReclaimSubmission());
}

SplatProjectionRequest SplatPreparationPassWithVulkan::StartFrame(
    const domain::frame::PinholeCamera& camera, const domain::splat::RenderSettings& settings,
    SplatTileGrid* tile_grid) {
  WaitForSort();
  uploader_.ValidateFrame(camera, settings);
  device_.CollectRetired();
  *tile_grid = SplatProjectionParameterCalculator::CalculateTileGrid(settings.image_width(),
                                                                     settings.image_height());
  const std::size_t group_count = CalculateProjectionGroupCount(projected_row_count());
  RequireDispatchableGroups(group_count);
  frame_ = VulkanSplatDeviceFrame{};
  recorded_ = SplatProjectedFrame{};
  banded_ = SplatProjectedFrame{};
  last_timings_ = SplatDevicePreparationTimings{};
  return CalculateProjectionRequest(camera, settings, *tile_grid, group_count);
}

void SplatPreparationPassWithVulkan::Record(vulkan::VulkanComputeRecording& recording,
                                            const domain::frame::PinholeCamera& camera,
                                            const domain::splat::RenderSettings& settings) {
  SplatTileGrid tile_grid;
  const SplatProjectionRequest request = StartFrame(camera, settings, &tile_grid);
  const vulkan::VulkanBuffer& device_counts =
      resources_->Buffer(SplatPreparationResourcesWithVulkan::kDeviceCounts,
                         SplatPreparationKernels::kDeviceCountBytes_);
  projection_.Record(recording, *resources_, request, device_counts);
  const SplatProjectedFrame projected =
      CalculateProjectedFrame(tile_grid, request, request.gaussian_count(), entry_capacity_);
  const std::size_t pair_count = std::max(projected.visible_count(), projected.entry_count());
  SplatSortBuffers buffers = AcquireSortOutputs(projected, pair_count);
  AcquireSortInputs(projected, pair_count, &buffers);
  const int result_buffer = RecordWholeFrameSort(recording, projected, buffers,
                                                 CalculateWholeFrameTileParameters(projected));
  StoreSortedFrame(projected, buffers, result_buffer);
  recorded_ = projected;
}

void SplatPreparationPassWithVulkan::RecordCountReadback(
    vulkan::VulkanComputeRecording& recording) {
  if (!recorded_.is_projected() || frame_.device_counts() == nullptr) {
    throw std::logic_error("Record a frame before reading its counts.");
  }
  recording.PrepareHostRead(*frame_.device_counts(),
                            resources_->Buffer(SplatPreparationResourcesWithVulkan::kCountReadback,
                                               SplatPreparationKernels::kDeviceCountBytes_),
                            SplatPreparationKernels::kDeviceCountBytes_);
}

SplatProjectionCounts SplatPreparationPassWithVulkan::ReadDeviceCounts() {
  WaitForSort();
  std::uint32_t words[2] = {0, 0};
  resources_
      ->Buffer(SplatPreparationResourcesWithVulkan::kCountReadback,
               SplatPreparationKernels::kDeviceCountBytes_)
      .Read(words, sizeof(words));
  SplatProjectionCounts counts;
  counts.set_visible_count(words[SplatPreparationKernels::kVisibleCountSlot_]);
  counts.set_entry_count(words[SplatPreparationKernels::kEntryCountSlot_]);
  last_timings_.set_visible_splat_count(static_cast<int>(counts.visible_count()));
  last_timings_.set_tile_entry_count(static_cast<std::int64_t>(counts.entry_count()));
  const std::size_t sorted_entry_count = std::min(counts.entry_count(), entry_capacity_);
  frame_.set_splat_count(
      static_cast<int>(std::min(counts.visible_count(), recorded_.visible_count())));
  frame_.set_tile_entry_count(static_cast<int>(sorted_entry_count));
  bands_ = SplatTileBinningCalculator::CalculateWholeFrameBand(recorded_.tile_count_y(),
                                                               sorted_entry_count);
  return counts;
}

std::size_t SplatPreparationPassWithVulkan::CalculateProjectionGroupCount(std::size_t count) const {
  return SplatPreparationDispatchCalculator::CalculateProjectionGroupCount(
      count, device_.handles().subgroup().size());
}

void SplatPreparationPassWithVulkan::RequireDispatchableGroups(std::size_t group_count) const {
  if (group_count > device_.handles().limits().maxComputeWorkGroupCount[0]) {
    throw std::invalid_argument(
        "The Gaussian set has more Gaussians than one Vulkan dispatch can project.");
  }
}

SplatProjectionRequest SplatPreparationPassWithVulkan::CalculateProjectionRequest(
    const domain::frame::PinholeCamera& camera, const domain::splat::RenderSettings& settings,
    const SplatTileGrid& tile_grid, std::size_t group_count) const {
  const std::size_t count = projected_row_count();
  SplatProjectionSetup setup;
  setup.set_gaussian_count(uploader_.gaussian_count());
  setup.set_sh_degree(uploader_.sh_degree());
  setup.set_sh_column_count(uploader_.sh_column_count());
  setup.set_tile_grid(tile_grid);
  setup.set_is_tile_culling(is_tile_culling_);
  setup.set_is_subgroup_per_gaussian(
      SplatPreparationDispatchCalculator::IsSubgroupPerGaussian(count));
  SplatProjectionRequest request;
  request.set_parameters(
      SplatProjectionParameterCalculator::CalculateParameters(camera, settings, setup));
  request.parameters().projected_count = static_cast<std::int32_t>(count);
  request.parameters().page_capacity = page_capacity_;
  request.parameters().entity_count = static_cast<std::int32_t>(entities_.size());
  request.parameters().row_entity_count = row_entity_count_;
  request.set_gaussian_count(count);
  request.set_group_count(group_count);
  request.set_external_gaussians(uploader_.external_gaussians());
  request.set_smoothing(uploader_.external_smoothing());
  request.parameters().has_smoothing = request.smoothing() != nullptr ? 1 : 0;
  request.set_gaussian_bytes(uploader_.gaussian_bytes());
  request.set_drawn_pages(page_capacity_ > 0 ? &drawn_pages_ : nullptr);
  request.set_drawn_page_fades(page_capacity_ > 0 ? &drawn_page_fades_ : nullptr);
  request.set_row_entities(row_entities_);
  request.set_entities(entities_.empty() ? nullptr : &entities_);
  return request;
}

void SplatPreparationPassWithVulkan::RequireIndexableTileEntries(std::size_t entry_count) {
  if (entry_count > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max())) {
    throw std::runtime_error(
        "The splats of this render overlap more tiles than 32-bit tile lists can index.");
  }
}

SplatProjectedFrame SplatPreparationPassWithVulkan::CalculateProjectedFrame(
    const SplatTileGrid& tile_grid, const SplatProjectionRequest& request,
    std::size_t visible_count, std::size_t entry_count) {
  SplatProjectedFrame projected;
  projected.set_is_projected(true);
  projected.set_count(request.gaussian_count());
  projected.set_visible_count(visible_count);
  projected.set_entry_count(entry_count);
  projected.set_tile_count(tile_grid.tile_count());
  projected.set_tile_size(tile_grid.tile_size());
  projected.set_tile_count_x(tile_grid.tile_count_x());
  projected.set_tile_count_y(tile_grid.tile_count_y());
  projected.set_image_width(request.parameters().image_width);
  projected.set_image_height(request.parameters().image_height);
  projected.set_cull_tiles(request.parameters().cull_tiles);
  projected.set_min_alpha(request.parameters().min_alpha);
  projected.set_page_capacity(request.parameters().page_capacity);
  return projected;
}

SplatSortBuffers SplatPreparationPassWithVulkan::AcquireSortOutputs(
    const SplatProjectedFrame& projected, std::size_t pair_count) {
  using Resources = SplatPreparationResourcesWithVulkan;
  const std::size_t visible_count = projected.visible_count();
  sorter_.ReserveEntryBuffers(*resources_, pair_count);
  SplatSortBuffers buffers;
  buffers.set_sorted_splats(
      &resources_->Buffer(Resources::kSortedSplats, visible_count * sizeof(GpuSplat)));
  buffers.set_sorted_depths(
      &resources_->Buffer(Resources::kSortedDepths, visible_count * sizeof(float)));
  buffers.set_sorted_indices(
      &resources_->Buffer(Resources::kSortedIndices, visible_count * sizeof(std::int32_t)));
  buffers.set_sorted_compensations(
      &resources_->Buffer(Resources::kSortedCompensations, visible_count * sizeof(float)));
  buffers.set_entry_offsets(
      &resources_->Buffer(Resources::kEntryOffsets, visible_count * sizeof(std::uint32_t)));
  buffers.set_tile_offsets(&resources_->Buffer(
      Resources::kTileOffsets, (projected.tile_count() + 1) * sizeof(std::int32_t)));
  return buffers;
}

void SplatPreparationPassWithVulkan::AcquireSortInputs(const SplatProjectedFrame& projected,
                                                       std::size_t pair_count,
                                                       SplatSortBuffers* buffers) {
  using Resources = SplatPreparationResourcesWithVulkan;
  const std::size_t histogram_count =
      SplatPreparationDispatchCalculator::CalculateRadixHistogramCount(pair_count);
  sorter_.ReserveScanLevels(
      *resources_, std::max({projected.count(), histogram_count, projected.visible_count()}));
  buffers->set_projected(&resources_->Buffer(Resources::kProjected, 0));
  buffers->set_depths(&resources_->Buffer(Resources::kDepths, 0));
  buffers->set_compensations(&resources_->Buffer(Resources::kCompensations, 0));
  buffers->set_tile_counts(&resources_->Buffer(Resources::kTileCounts, 0));
  buffers->set_visible_offsets(&resources_->Buffer(Resources::kVisibleOffsets, 0));
  buffers->set_device_counts(sorter_.entry_buffers().device_counts());
  if (projected.page_capacity() > 0 && projected.count() > 0) {
    buffers->set_drawn_pages(&resources_->Buffer(Resources::kDrawnPages, 0));
    buffers->set_page_capacity(static_cast<std::uint32_t>(projected.page_capacity()));
  }
}

int SplatPreparationPassWithVulkan::RecordWholeFrameSort(vulkan::VulkanComputeRecording& recording,
                                                         const SplatProjectedFrame& projected,
                                                         const SplatSortBuffers& buffers,
                                                         const VulkanTileParameters& parameters) {
  int result_buffer = 0;
  if (projected.visible_count() > 0) {
    RecordDepthOrder(recording, projected, buffers);
    result_buffer = RecordTileLists(recording, *buffers.sorted_splats(), *buffers.entry_offsets(),
                                    parameters, projected.tile_count());
  }
  tile_binning_.RecordTileOffsets(recording, sorter_.entry_buffers(), result_buffer,
                                  *buffers.tile_offsets(), parameters, projected.tile_count());
  return result_buffer;
}

void SplatPreparationPassWithVulkan::RecordDepthOrder(vulkan::VulkanComputeRecording& recording,
                                                      const SplatProjectedFrame& projected,
                                                      const SplatSortBuffers& buffers) {
  sorter_.RecordExclusiveScan(recording, *buffers.visible_offsets(),
                              static_cast<std::uint32_t>(projected.count()));
  depth_order_.RecordCompaction(recording, buffers, sorter_.entry_buffers(), projected.count());
  const int depth_buffer =
      sorter_.RecordRadixSort(recording, static_cast<std::uint32_t>(projected.visible_count()),
                              kDepthKeyBits_, SplatPreparationKernels::kVisibleCountSlot_);
  depth_order_.RecordGather(recording, buffers, *sorter_.entry_buffers().values()[depth_buffer],
                            projected.visible_count());
}

int SplatPreparationPassWithVulkan::RecordTileLists(vulkan::VulkanComputeRecording& recording,
                                                    const vulkan::VulkanBuffer& sorted_splats,
                                                    const vulkan::VulkanBuffer& entry_offsets,
                                                    const VulkanTileParameters& parameters,
                                                    std::size_t tile_count) {
  sorter_.RecordExclusiveScan(recording, entry_offsets, parameters.splat_count);
  tile_binning_.RecordTileEntries(recording, sorted_splats, entry_offsets, sorter_.entry_buffers(),
                                  parameters);
  const int result_buffer =
      sorter_.RecordRadixSort(recording, parameters.entry_count,
                              SplatTileBinningCalculator::CalculateTileKeyBits(tile_count),
                              SplatPreparationKernels::kEntryCountSlot_);
  tile_binning_.RecordTileEntrySplats(recording, sorter_.entry_buffers(), result_buffer,
                                      parameters);
  return result_buffer;
}

void SplatPreparationPassWithVulkan::BinInBands(const SplatProjectionCounts& counts) {
  if (!recorded_.is_projected()) {
    throw std::logic_error("Record a frame before binning it in bands.");
  }
  banded_ = recorded_;
  banded_.set_visible_count(std::min(counts.visible_count(), recorded_.visible_count()));
  banded_.set_entry_count(counts.entry_count());
  frame_.set_splat_count(static_cast<int>(banded_.visible_count()));
  bands_ = SplatTileBinningCalculator::CalculateBands(ReadRowCounts(banded_),
                                                      banded_.tile_count_y(), entry_capacity_);
  current_band_ = -1;
  BinBand(0);
}

std::vector<std::uint32_t> SplatPreparationPassWithVulkan::ReadRowCounts(
    const SplatProjectedFrame& banded) {
  vulkan::VulkanBuffer& row_counts = resources_->Buffer(
      SplatPreparationResourcesWithVulkan::kRowCounts, CalculateRowCountBytes(banded));
  vulkan::VulkanComputeRecording recording(device_, resources_->frames(), resources_->uploads());
  recording.Fill(row_counts, 0, CalculateRowCountBytes(banded));
  if (banded.visible_count() > 0) {
    tile_binning_.RecordRowCounts(recording, *frame_.sorted_splats(), row_counts,
                                  CalculateWholeFrameTileParameters(banded));
  }
  recording.MakeHostReadable(row_counts);
  recording.SubmitAndWait();
  std::vector<std::uint32_t> row_entries(static_cast<std::size_t>(banded.tile_count_y()));
  row_counts.Read(row_entries.data(), CalculateRowCountBytes(banded));
  return row_entries;
}

void SplatPreparationPassWithVulkan::StoreSortedFrame(const SplatProjectedFrame& projected,
                                                      const SplatSortBuffers& buffers,
                                                      int result_buffer) {
  VulkanSplatDeviceFrame& frame = frame_;
  frame.set_sorted_splats(buffers.sorted_splats());
  frame.set_sorted_depths(buffers.sorted_depths());
  frame.set_tile_offsets(buffers.tile_offsets());
  frame.set_tile_splats(sorter_.entry_buffers().tile_splats());
  frame.set_tile_positions(sorter_.entry_buffers().values()[result_buffer]);
  frame.set_entry_offsets(buffers.entry_offsets());
  frame.set_image_width(projected.image_width());
  frame.set_image_height(projected.image_height());
  frame.set_splat_count(static_cast<int>(projected.visible_count()));
  frame.set_tile_size(projected.tile_size());
  frame.set_tile_count_x(projected.tile_count_x());
  frame.set_tile_count_y(projected.tile_count_y());
  frame.set_tile_entry_count(static_cast<int>(projected.entry_count()));
  frame.set_sorted_indices(buffers.sorted_indices());
  frame.set_sorted_compensations(buffers.sorted_compensations());
  frame.set_device_counts(buffers.device_counts());
  frame.set_band_row_begin(0);
  frame.set_band_row_end(projected.tile_count_y());
  bands_ = SplatTileBinningCalculator::CalculateWholeFrameBand(projected.tile_count_y(),
                                                               projected.entry_count());
  current_band_ = 0;
}

VulkanTileParameters SplatPreparationPassWithVulkan::CalculateWholeFrameTileParameters(
    const SplatProjectedFrame& projected) {
  return SplatTileBinningCalculator::CalculateTileParameters(
      projected, projected.visible_count(), projected.entry_count(), {0, projected.tile_count_y()});
}

std::size_t SplatPreparationPassWithVulkan::CalculateRowCountBytes(
    const SplatProjectedFrame& projected) {
  return static_cast<std::size_t>(projected.tile_count_y()) * sizeof(std::uint32_t);
}

void SplatPreparationPassWithVulkan::BinBand(int band) {
  WaitForSort();
  RequireBand(band);
  if (band == current_band_) {
    return;
  }
  if (!banded_.is_projected()) {
    throw std::logic_error("Only a frame split into bands bins a band again.");
  }
  const std::size_t splat_count = static_cast<std::size_t>(frame_.splat_count());
  const std::size_t entry_count = bands_.entry_counts()[static_cast<std::size_t>(band)];
  RequireIndexableTileEntries(entry_count);
  const SplatSortBuffers buffers = AcquireBandBuffers(splat_count);
  current_band_ = -1;
  const std::pair<int, int> rows = bands_.rows()[static_cast<std::size_t>(band)];
  const VulkanTileParameters parameters =
      SplatTileBinningCalculator::CalculateTileParameters(banded_, splat_count, entry_count, rows);
  vulkan::VulkanComputeRecording recording(device_, resources_->frames(), resources_->uploads());
  const int result_buffer = RecordBand(recording, buffers, parameters);
  recording.SubmitAndWait();
  StoreBandFrame(buffers, result_buffer, entry_count, rows);
  current_band_ = band;
}

void SplatPreparationPassWithVulkan::RequireBand(int band) const {
  if (band < 0 || band >= band_count()) {
    throw std::out_of_range("No such tile-row band in the prepared frame.");
  }
}

SplatSortBuffers SplatPreparationPassWithVulkan::AcquireBandBuffers(std::size_t splat_count) {
  using Resources = SplatPreparationResourcesWithVulkan;
  const std::size_t pair_count =
      std::max(splat_count, SplatTileBinningCalculator::CalculateLargestEntryCount(bands_));
  const std::size_t histogram_count =
      SplatPreparationDispatchCalculator::CalculateRadixHistogramCount(pair_count);
  sorter_.ReserveEntryBuffers(*resources_, pair_count);
  sorter_.ReserveScanLevels(*resources_, std::max(histogram_count, splat_count));
  SplatSortBuffers buffers;
  buffers.set_sorted_splats(&resources_->Buffer(Resources::kSortedSplats, 0));
  buffers.set_entry_offsets(&resources_->Buffer(Resources::kEntryOffsets, 0));
  buffers.set_tile_offsets(&resources_->Buffer(Resources::kTileOffsets,
                                               (banded_.tile_count() + 1) * sizeof(std::int32_t)));
  return buffers;
}

int SplatPreparationPassWithVulkan::RecordBand(vulkan::VulkanComputeRecording& recording,
                                               const SplatSortBuffers& buffers,
                                               const VulkanTileParameters& parameters) {
  recording.Fill(*sorter_.entry_buffers().device_counts(), parameters.entry_count,
                 sizeof(std::uint32_t),
                 SplatPreparationKernels::kEntryCountSlot_ * sizeof(std::uint32_t));
  int result_buffer = 0;
  if (parameters.splat_count > 0) {
    tile_binning_.RecordBandCounts(recording, *buffers.sorted_splats(), *buffers.entry_offsets(),
                                   parameters);
    result_buffer = RecordTileLists(recording, *buffers.sorted_splats(), *buffers.entry_offsets(),
                                    parameters, banded_.tile_count());
  }
  tile_binning_.RecordTileOffsets(recording, sorter_.entry_buffers(), result_buffer,
                                  *buffers.tile_offsets(), parameters, banded_.tile_count());
  return result_buffer;
}

void SplatPreparationPassWithVulkan::StoreBandFrame(const SplatSortBuffers& buffers,
                                                    int result_buffer, std::size_t entry_count,
                                                    std::pair<int, int> rows) {
  frame_.set_tile_offsets(buffers.tile_offsets());
  frame_.set_tile_splats(sorter_.entry_buffers().tile_splats());
  frame_.set_tile_positions(sorter_.entry_buffers().values()[result_buffer]);
  frame_.set_entry_offsets(buffers.entry_offsets());
  frame_.set_device_counts(sorter_.entry_buffers().device_counts());
  frame_.set_tile_entry_count(static_cast<int>(entry_count));
  frame_.set_band_row_begin(rows.first);
  frame_.set_band_row_end(rows.second);
}

const VulkanSplatDeviceFrame& SplatPreparationPassWithVulkan::device_frame() const {
  WaitForSort();
  return frame_;
}

void SplatPreparationPassWithVulkan::ReleaseBuffers() {
  WaitForSort();
  resources_->ReleaseAll();
  sorter_.ForgetBuffers();
  uploader_.Release();
  frame_ = VulkanSplatDeviceFrame{};
  recorded_ = SplatProjectedFrame{};
  banded_ = SplatProjectedFrame{};
}

int SplatPreparationPassWithVulkan::gaussian_count() const {
  return uploader_.gaussian_count();
}

void SplatPreparationPassWithVulkan::set_tile_culling(bool is_enabled) {
  is_tile_culling_ = is_enabled;
}

std::size_t SplatPreparationPassWithVulkan::entry_capacity() const {
  return entry_capacity_;
}

bool SplatPreparationPassWithVulkan::ExceedsEntryCapacity(
    const SplatProjectionCounts& counts) const {
  return counts.entry_count() > entry_capacity_;
}

const SplatDevicePreparationTimings& SplatPreparationPassWithVulkan::last_timings() const {
  return last_timings_;
}

int SplatPreparationPassWithVulkan::band_count() const {
  return static_cast<int>(bands_.rows().size());
}

std::pair<int, int> SplatPreparationPassWithVulkan::band_rows(int band) const {
  return bands_.rows().at(static_cast<std::size_t>(band));
}

std::size_t SplatPreparationPassWithVulkan::band_entry_count(int band) const {
  return bands_.entry_counts().at(static_cast<std::size_t>(band));
}

int SplatPreparationPassWithVulkan::current_band() const {
  return current_band_;
}

}  // namespace phase::infrastructure::splat
