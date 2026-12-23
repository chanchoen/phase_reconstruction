#include "infrastructure/splat/training/splat_backward_pass_with_vulkan.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "infrastructure/splat/training/splat_densify_kernels.h"
#include "infrastructure/splat/training/splat_raster_kernels.h"
#include "infrastructure/splat/training/splat_raster_parameter_calculator.h"

namespace phase::infrastructure::splat {

SplatBackwardPassWithVulkan::SplatBackwardPassWithVulkan(vulkan::VulkanDevice& device,
                                                         SplatRasterResourcesWithVulkan& resources)
    : device_(device),
      resources_(resources),
      checkpoints_(device, SplatRasterKernels::Description(
                               "calculate_splat_backward_checkpoints",
                               SplatRasterKernels::CalculateSplatBackwardCheckpoints(),
                               {0, 1, 2, 3, 4, 5}, sizeof(VulkanBackwardTilePushConstants), {})),
      per_chunk_(device, ChunkKernelDescription(false)),
      per_chunk_with_removal_costs_(device, ChunkKernelDescription(true)),
      chunk_counts_(device, SplatRasterKernels::Description(
                                "count_backward_chunks", SplatRasterKernels::CountBackwardChunks(),
                                {0, 1, 2}, sizeof(VulkanBackwardChunkCountPushConstants), {})),
      accumulate_(device, SplatRasterKernels::Description(
                              "accumulate_splat_screen_gradients_in_band",
                              SplatRasterKernels::AccumulateSplatScreenGradientsInBand(),
                              {0, 1, 2, 3}, sizeof(VulkanBandAccumulatePushConstants),
                              {SplatRasterKernels::kLineWorkgroupSize_})),
      scatter_slots_(device, SplatRasterKernels::Description(
                                 "scatter_sorted_slots", SplatRasterKernels::ScatterSortedSlots(),
                                 {0, 2, 3}, sizeof(VulkanScatterSlotsPushConstants),
                                 {SplatRasterKernels::kLineWorkgroupSize_})),
      parameter_gradients_(device, SplatRasterKernels::Description(
                                       "calculate_splat_parameter_gradients",
                                       SplatRasterKernels::CalculateSplatParameterGradients(),
                                       {0, 1, 2, 3, 4, 5, 6, 7, 8},
                                       sizeof(VulkanSplatParameterGradientParameters), {})),
      densify_gradients_(device, {"accumulate_densify_gradients",
                                  SplatDensifyKernels::AccumulateGradients(),
                                  {0, 1, 2, 3},
                                  sizeof(VulkanDensifyAccumulateConstants),
                                  {}}),
      removal_costs_(device, {"accumulate_removal_costs",
                              SplatDensifyKernels::AccumulateRemovalCosts(),
                              {0, 1, 2, 3, 4},
                              sizeof(VulkanRemovalCostAccumulateConstants),
                              {}}) {}

vulkan::VulkanComputeKernelDescription SplatBackwardPassWithVulkan::ChunkKernelDescription(
    bool collects_removal_cost) {
  const char* name = collects_removal_cost
                         ? "compute_splat_tile_entry_gradients_and_removal_costs_per_chunk_subgroup"
                         : "compute_splat_tile_entry_gradients_per_chunk_subgroup";
  const vulkan::VulkanSpirv spirv =
      collects_removal_cost
          ? SplatRasterKernels::ComputeSplatTileEntryGradientsAndRemovalCostsPerChunkSubgroup()
          : SplatRasterKernels::ComputeSplatTileEntryGradientsPerChunkSubgroup();
  std::vector<std::uint32_t> bindings = {0, 1, 2, 3, 4, 5, 6, 7, 8, 10};
  if (collects_removal_cost) {
    bindings.insert(bindings.end() - 1, 9);
  }
  vulkan::VulkanComputeKernelDescription description = SplatRasterKernels::Description(
      name, spirv, std::move(bindings), sizeof(VulkanPerChunkBackwardPushConstants), {});
  description.set_required_subgroup_size(SplatRasterKernels::kChunkSubgroupSize_);
  return description;
}

domain::splat::GaussianSetGradients SplatBackwardPassWithVulkan::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings, SplatPreparationPassWithVulkan& prepared,
    const VulkanResidentGaussians& resident) {
  ValidateInputs(gaussians, settings, prepared, resident);
  const BackwardShape shape = CalculateBackwardShape(gaussians, settings, prepared);
  domain::splat::GaussianSetGradients result;
  if (shape.splat_count == 0 || shape.count == 0) {
    FinishEmptyBackward(shape, resident);
    return result;
  }
  ValidateDispatchSize(shape);
  const VulkanSplatParameterGradientParameters parameters =
      CalculateGradientParameters(gaussians, camera, settings, shape, resident);
  const BackwardBuffers buffers = AcquireBackwardBuffers(shape, settings, resident);
  for (int band = 0; band < prepared.band_count(); ++band) {
    RecordBandBackward(prepared, settings, band, shape, buffers);
  }
  vulkan::VulkanComputeRecording recording(device_, resources_.frames(), resources_.uploads());
  RecordParameterGradientDispatches(recording, prepared.device_frame(), settings, shape, parameters,
                                    buffers, resident);
  recording.MakeHostReadable(*buffers.pose_sums);
  recording.SubmitAndWait();
  if (settings.collects_camera_pose_gradient()) {
    result.set_camera_pose(SumCameraPoseGroups(*buffers.pose_sums, shape.group_count));
  }
  return result;
}

void SplatBackwardPassWithVulkan::RecordOnDevice(vulkan::VulkanComputeRecording& recording,
                                                 const domain::splat::GaussianSet& gaussians,
                                                 const domain::frame::PinholeCamera& camera,
                                                 const domain::splat::RenderSettings& settings,
                                                 SplatPreparationPassWithVulkan& prepared,
                                                 const VulkanResidentGaussians& resident) {
  ValidateInputs(gaussians, settings, prepared, resident);
  const VulkanSplatDeviceFrame& frame = prepared.device_frame();
  if (prepared.band_count() != 1) {
    throw std::logic_error("Only a single-band frame records its backward.");
  }
  const BackwardShape shape = CalculateBackwardShape(gaussians, settings, prepared);
  ValidateDispatchSize(shape);
  const VulkanSplatParameterGradientParameters parameters =
      CalculateGradientParameters(gaussians, camera, settings, shape, resident);
  const BackwardBuffers buffers = AcquireBackwardBuffers(shape, settings, resident);
  RecordBand(recording, frame, settings, 0, 1, shape, buffers);
  RecordParameterGradientDispatches(recording, frame, settings, shape, parameters, buffers,
                                    resident);
  recording.MakeHostReadable(*buffers.pose_sums);
  recorded_pose_sums_ = buffers.pose_sums;
  recorded_pose_groups_ = shape.group_count;
}

domain::frame::CameraPoseVector SplatBackwardPassWithVulkan::ReadCameraPose() const {
  if (recorded_pose_sums_ == nullptr) {
    throw std::logic_error("No recorded backward holds camera pose sums.");
  }
  return SumCameraPoseGroups(*recorded_pose_sums_, recorded_pose_groups_);
}

void SplatBackwardPassWithVulkan::ValidateInputs(const domain::splat::GaussianSet& gaussians,
                                                 const domain::splat::RenderSettings& settings,
                                                 SplatPreparationPassWithVulkan& prepared,
                                                 const VulkanResidentGaussians& resident) {
  if (resident.count() != gaussians.size() ||
      resident.sh_column_count() != gaussians.sh_coefficients().cols() ||
      resident.parameters() == nullptr || resident.gradients() == nullptr) {
    throw std::invalid_argument("The resident Gaussians do not hold the given set.");
  }
  SplatRasterParameterCalculator::ValidateFrameSize(prepared.device_frame(), settings);
  if (prepared.device_frame().tile_size() != SplatRasterKernels::kBackwardTileSize_) {
    throw std::invalid_argument("The Vulkan backward needs 16 x 16 tiles.");
  }
}

SplatBackwardPassWithVulkan::BackwardShape SplatBackwardPassWithVulkan::CalculateBackwardShape(
    const domain::splat::GaussianSet& gaussians, const domain::splat::RenderSettings& settings,
    SplatPreparationPassWithVulkan& prepared) {
  BackwardShape shape;
  shape.count = gaussians.size();
  shape.sh_columns = gaussians.sh_coefficients().cols();
  shape.rows = static_cast<std::size_t>(shape.count);
  shape.columns =
      VulkanResidentGaussians::kGeometryColumns_ + static_cast<std::size_t>(shape.sh_columns);
  shape.splat_count = static_cast<std::size_t>(std::max(prepared.device_frame().splat_count(), 0));
  shape.group_count = (shape.rows + SplatRasterKernels::kParameterWorkgroupSize_ - 1) /
                      SplatRasterKernels::kParameterWorkgroupSize_;
  shape.pixel_count = static_cast<std::size_t>(settings.image_width()) *
                      static_cast<std::size_t>(settings.image_height());
  return shape;
}

void SplatBackwardPassWithVulkan::FinishEmptyBackward(const BackwardShape& shape,
                                                      const VulkanResidentGaussians& resident) {
  if (shape.rows > 0) {
    vulkan::VulkanComputeRecording recording(device_, resources_.frames(), resources_.uploads());
    recording.Fill(*resident.gradients(), 0, shape.columns * shape.rows * sizeof(float));
    recording.SubmitAndWait();
  }
}

void SplatBackwardPassWithVulkan::ValidateDispatchSize(const BackwardShape& shape) const {
  if (shape.columns * shape.rows > std::numeric_limits<std::uint32_t>::max()) {
    throw std::invalid_argument("The Gaussian set is too large for the Vulkan backward.");
  }
  if (shape.group_count > device_.handles().limits().maxComputeWorkGroupCount[0]) {
    throw std::invalid_argument(
        "The Gaussian set has more Gaussians than one Vulkan dispatch holds.");
  }
}

VulkanSplatParameterGradientParameters SplatBackwardPassWithVulkan::CalculateGradientParameters(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings, const BackwardShape& shape,
    const VulkanResidentGaussians& resident) {
  VulkanSplatParameterGradientParameters parameters;
  parameters.gaussian_count = static_cast<std::int32_t>(shape.count);
  parameters.splat_count = static_cast<std::int32_t>(shape.splat_count);
  parameters.sh_degree = std::min(gaussians.sh_degree(), settings.max_sh_degree());
  parameters.sh_column_count = static_cast<std::int32_t>(shape.sh_columns);
  parameters.image_width = camera.width();
  parameters.image_height = camera.height();
  parameters.has_smoothing = resident.densify() != nullptr ? 1 : 0;
  parameters.fx = camera.fx();
  parameters.fy = camera.fy();
  parameters.cx = camera.cx();
  parameters.cy = camera.cy();
  parameters.frustum_margin = core::geometry::EwaProjectionOptions{}.frustum_margin();
  parameters.dilation = core::geometry::EwaProjectionCalculator::kDilation2d_;
  const Eigen::Matrix3f& world_to_camera = camera.rotation_camera_from_world();
  const Eigen::Vector3f& translation = camera.translation_camera_from_world();
  for (int row = 0; row < 3; ++row) {
    for (int column = 0; column < 3; ++column) {
      parameters.rotation[3 * row + column] = world_to_camera(row, column);
    }
    parameters.translation[row] = translation(row);
  }
  const Eigen::Vector3f camera_center = -world_to_camera.transpose() * translation;
  for (int axis = 0; axis < 3; ++axis) {
    parameters.camera_center[axis] = camera_center(axis);
  }
  return parameters;
}

SplatBackwardPassWithVulkan::BackwardBuffers SplatBackwardPassWithVulkan::AcquireBackwardBuffers(
    const BackwardShape& shape, const domain::splat::RenderSettings& settings,
    const VulkanResidentGaussians& resident) {
  BackwardBuffers buffers;
  buffers.parameters = resident.parameters();
  buffers.gradients = resident.gradients();
  buffers.smoothing = resident.densify();
  buffers.mean_pixels =
      &resources_.Buffer(Resources::kMeanPixels, kMeanPixelColumns_ * shape.rows * sizeof(float));
  buffers.sorted_slots =
      &resources_.Buffer(Resources::kSortedSlots, shape.rows * sizeof(std::int32_t));
  buffers.pose_sums =
      &resources_.Buffer(Resources::kPoseSums, kPoseTerms_ * shape.group_count * sizeof(float));
  buffers.image_gradient = &resources_.Buffer(
      Resources::kImageGradient, Resources::kImagePlanes_ * shape.pixel_count * sizeof(float));
  buffers.screen_gradients = &resources_.Buffer(Resources::kScreenGradients,
                                                shape.splat_count * sizeof(GpuSplatScreenGradient));
  if (settings.collects_removal_cost() && resident.densify() != nullptr) {
    buffers.removal_costs = resident.densify();
  }
  return buffers;
}

void SplatBackwardPassWithVulkan::RecordBandBackward(SplatPreparationPassWithVulkan& prepared,
                                                     const domain::splat::RenderSettings& settings,
                                                     int band, const BackwardShape& shape,
                                                     const BackwardBuffers& buffers) {
  prepared.BinBand(band);
  const VulkanSplatDeviceFrame& frame = prepared.device_frame();
  vulkan::VulkanComputeRecording recording(device_, resources_.frames(), resources_.uploads());
  RecordBand(recording, frame, settings, band, prepared.band_count(), shape, buffers);
  recording.SubmitAndWait();
}

void SplatBackwardPassWithVulkan::RecordBand(vulkan::VulkanComputeRecording& recording,
                                             const VulkanSplatDeviceFrame& frame,
                                             const domain::splat::RenderSettings& settings,
                                             int band, int band_count, const BackwardShape& shape,
                                             const BackwardBuffers& buffers) {
  const int band_rows = frame.band_row_end() - frame.band_row_begin();
  const GpuCompositingParameters compositing =
      SplatRasterParameterCalculator::CalculateCompositingParameters(settings, frame);
  if (band_rows > 0 && frame.tile_entry_count() > 0) {
    const BandBackwardBuffers band_buffers =
        AcquireBandBuffers(frame, band_count, buffers.removal_costs != nullptr);
    RecordChunkCounts(recording, frame, band_buffers);
    if (!band_buffers.reuses_forward_checkpoints) {
      RecordCheckpoints(recording, frame, compositing, band_buffers);
    }
    RecordPerChunkGradients(recording, frame, compositing, buffers, band_buffers);
    RecordBandAccumulation(recording, frame, compositing, band == 0, shape, buffers, band_buffers);
    if (band_buffers.tile_entry_removal_costs != nullptr) {
      RecordRemovalCostAccumulation(recording, frame, band == 0, shape, buffers, band_buffers);
    }
  } else if (band == 0) {
    ClearScreenGradients(recording, shape, buffers);
  }
}

SplatBackwardPassWithVulkan::BandBackwardBuffers SplatBackwardPassWithVulkan::AcquireBandBuffers(
    const VulkanSplatDeviceFrame& frame, int band_count, bool collects_removal_cost) {
  const std::size_t tile_count_x = static_cast<std::size_t>(frame.tile_count_x());
  const std::size_t band_rows =
      static_cast<std::size_t>(frame.band_row_end() - frame.band_row_begin());
  BandBackwardBuffers band_buffers;
  band_buffers.band_tiles = band_rows * tile_count_x;
  band_buffers.first_tile = static_cast<std::size_t>(frame.band_row_begin()) * tile_count_x;
  band_buffers.chunk_offsets = &resources_.Buffer(
      Resources::kChunkOffsets, (band_buffers.band_tiles + 1) * sizeof(std::int32_t));
  band_buffers.dispatch_arguments =
      &resources_.Buffer(Resources::kDispatchArguments, sizeof(VkDispatchIndirectCommand));
  band_buffers.reuses_forward_checkpoints = resources_.has_forward_checkpoints() && band_count == 1;
  band_buffers.checkpoints = resources_.AcquireCheckpointBuffers(frame);
  const std::size_t entry_count = static_cast<std::size_t>(frame.tile_entry_count());
  band_buffers.tile_entry_gradients = &resources_.Buffer(
      Resources::kTileEntryGradients, entry_count * sizeof(GpuSplatScreenGradient));
  if (collects_removal_cost) {
    band_buffers.tile_entry_removal_costs =
        &resources_.Buffer(Resources::kTileEntryRemovalCosts, entry_count * sizeof(float));
  }
  return band_buffers;
}

void SplatBackwardPassWithVulkan::RecordChunkCounts(vulkan::VulkanComputeRecording& recording,
                                                    const VulkanSplatDeviceFrame& frame,
                                                    const BandBackwardBuffers& band_buffers) {
  VulkanBackwardChunkCountPushConstants constants{};
  constants.band_tile_count = static_cast<std::int32_t>(band_buffers.band_tiles);
  constants.first_tile = static_cast<std::int32_t>(band_buffers.first_tile);
  constants.max_groups_x = static_cast<std::int32_t>(std::min<std::uint32_t>(
      device_.handles().limits().maxComputeWorkGroupCount[0],
      static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max())));
  constants.chunks_per_group =
      static_cast<std::int32_t>(SplatRasterKernels::kSubgroupChunksPerGroup_);
  recording.Dispatch(chunk_counts_,
                     {{frame.tile_offsets(), kRead_},
                      {band_buffers.chunk_offsets, kWrite_},
                      {band_buffers.dispatch_arguments, kWrite_}},
                     &constants, sizeof(constants), 1);
}

void SplatBackwardPassWithVulkan::RecordCheckpoints(vulkan::VulkanComputeRecording& recording,
                                                    const VulkanSplatDeviceFrame& frame,
                                                    const GpuCompositingParameters& compositing,
                                                    const BandBackwardBuffers& band_buffers) {
  VulkanBackwardTilePushConstants constants{};
  constants.parameters = compositing;
  constants.band_row_begin = frame.band_row_begin();
  constants.band_row_end = frame.band_row_end();
  recording.Dispatch(checkpoints_,
                     {{frame.sorted_splats(), kRead_},
                      {frame.tile_offsets(), kRead_},
                      {frame.tile_splats(), kRead_},
                      {band_buffers.checkpoints.checkpoints(), kWrite_},
                      {band_buffers.checkpoints.pixel_finals(), kWrite_},
                      {band_buffers.checkpoints.pixel_lasts(), kWrite_}},
                     &constants, sizeof(constants),
                     static_cast<std::uint32_t>(frame.tile_count_x()),
                     static_cast<std::uint32_t>(frame.band_row_end() - frame.band_row_begin()));
}

void SplatBackwardPassWithVulkan::RecordPerChunkGradients(
    vulkan::VulkanComputeRecording& recording, const VulkanSplatDeviceFrame& frame,
    const GpuCompositingParameters& compositing, const BackwardBuffers& buffers,
    const BandBackwardBuffers& band_buffers) {
  VulkanPerChunkBackwardPushConstants constants{};
  constants.parameters = compositing;
  constants.band_row_begin = frame.band_row_begin();
  constants.band_row_end = frame.band_row_end();
  constants.band_tile_count = static_cast<std::int32_t>(band_buffers.band_tiles);
  std::vector<vulkan::VulkanBufferUse> uses = {{frame.sorted_splats(), kRead_},
                                               {frame.tile_offsets(), kRead_},
                                               {frame.tile_splats(), kRead_},
                                               {buffers.image_gradient, kRead_},
                                               {band_buffers.checkpoints.checkpoints(), kRead_},
                                               {band_buffers.chunk_offsets, kRead_},
                                               {band_buffers.checkpoints.pixel_finals(), kRead_},
                                               {band_buffers.checkpoints.pixel_lasts(), kRead_},
                                               {band_buffers.tile_entry_gradients, kWrite_}};
  const bool collects_removal_cost = band_buffers.tile_entry_removal_costs != nullptr;
  if (collects_removal_cost) {
    uses.push_back({band_buffers.tile_entry_removal_costs, kWrite_});
  }
  uses.push_back({frame.tile_positions(), kRead_});
  recording.DispatchIndirect(collects_removal_cost ? per_chunk_with_removal_costs_ : per_chunk_,
                             uses, &constants, sizeof(constants), *band_buffers.dispatch_arguments);
}

void SplatBackwardPassWithVulkan::RecordBandAccumulation(
    vulkan::VulkanComputeRecording& recording, const VulkanSplatDeviceFrame& frame,
    const GpuCompositingParameters& compositing, bool is_first_band, const BackwardShape& shape,
    const BackwardBuffers& buffers, const BandBackwardBuffers& band_buffers) {
  VulkanBandAccumulatePushConstants constants{};
  constants.parameters = compositing;
  constants.band_row_begin = frame.band_row_begin();
  constants.band_row_end = frame.band_row_end();
  constants.is_first = is_first_band ? 1 : 0;
  constants.entry_count = frame.tile_entry_count();
  recording.Dispatch(accumulate_,
                     {{frame.entry_offsets(), kRead_},
                      {band_buffers.tile_entry_gradients, kRead_},
                      {buffers.screen_gradients, kReadWrite_},
                      {frame.device_counts(), kRead_}},
                     &constants, sizeof(constants),
                     SplatRasterParameterCalculator::CalculateGroupCount(
                         shape.splat_count, SplatRasterKernels::kLineWorkgroupSize_));
}

void SplatBackwardPassWithVulkan::RecordRemovalCostAccumulation(
    vulkan::VulkanComputeRecording& recording, const VulkanSplatDeviceFrame& frame,
    bool is_first_band, const BackwardShape& shape, const BackwardBuffers& buffers,
    const BandBackwardBuffers& band_buffers) {
  VulkanRemovalCostAccumulateConstants constants{};
  constants.count = static_cast<std::uint32_t>(shape.rows);
  constants.splat_count = static_cast<std::uint32_t>(shape.splat_count);
  constants.entry_count = static_cast<std::uint32_t>(frame.tile_entry_count());
  constants.is_first_band = is_first_band ? 1u : 0u;
  recording.Dispatch(removal_costs_,
                     {{frame.entry_offsets(), kRead_},
                      {frame.sorted_indices(), kRead_},
                      {band_buffers.tile_entry_removal_costs, kRead_},
                      {buffers.removal_costs, kReadWrite_},
                      {frame.device_counts(), kRead_}},
                     &constants, sizeof(constants),
                     SplatRasterParameterCalculator::CalculateGroupCount(
                         shape.splat_count, SplatDensifyKernels::kLineWorkgroupSize_));
}

void SplatBackwardPassWithVulkan::ClearScreenGradients(vulkan::VulkanComputeRecording& recording,
                                                       const BackwardShape& shape,
                                                       const BackwardBuffers& buffers) {
  recording.Fill(*buffers.screen_gradients, 0, shape.splat_count * sizeof(GpuSplatScreenGradient));
}

void SplatBackwardPassWithVulkan::RecordParameterGradientDispatches(
    vulkan::VulkanComputeRecording& recording, const VulkanSplatDeviceFrame& frame,
    const domain::splat::RenderSettings& settings, const BackwardShape& shape,
    const VulkanSplatParameterGradientParameters& parameters, const BackwardBuffers& buffers,
    const VulkanResidentGaussians& resident) {
  RecordParameterGradients(recording, frame, shape, parameters, buffers);
  if (settings.collects_densify_gradients() && resident.densify() != nullptr) {
    RecordDensifyGradients(recording, frame, settings, shape, buffers, resident);
  }
}

void SplatBackwardPassWithVulkan::RecordParameterGradients(
    vulkan::VulkanComputeRecording& recording, const VulkanSplatDeviceFrame& frame,
    const BackwardShape& shape, const VulkanSplatParameterGradientParameters& parameters,
    const BackwardBuffers& buffers) {
  recording.Fill(*buffers.sorted_slots, kUnsortedSlot_, shape.rows * sizeof(std::int32_t));
  const VulkanScatterSlotsPushConstants scatter_constants{
      static_cast<std::int32_t>(shape.splat_count)};
  recording.Dispatch(scatter_slots_,
                     {{frame.sorted_indices(), kRead_},
                      {buffers.sorted_slots, kWrite_},
                      {frame.device_counts(), kRead_}},
                     &scatter_constants, sizeof(scatter_constants),
                     SplatRasterParameterCalculator::CalculateGroupCount(
                         shape.splat_count, SplatRasterKernels::kLineWorkgroupSize_));
  recording.Dispatch(
      parameter_gradients_,
      {{buffers.parameters, kRead_},
       {frame.sorted_splats(), kRead_},
       {buffers.sorted_slots, kRead_},
       {frame.sorted_compensations(), kRead_},
       {buffers.screen_gradients, kRead_},
       {buffers.smoothing != nullptr ? buffers.smoothing : buffers.parameters, kRead_},
       {buffers.gradients, kWrite_},
       {buffers.mean_pixels, kWrite_},
       {buffers.pose_sums, kWrite_}},
      &parameters, sizeof(parameters), static_cast<std::uint32_t>(shape.group_count));
}

void SplatBackwardPassWithVulkan::RecordDensifyGradients(
    vulkan::VulkanComputeRecording& recording, const VulkanSplatDeviceFrame& frame,
    const domain::splat::RenderSettings& settings, const BackwardShape& shape,
    const BackwardBuffers& buffers, const VulkanResidentGaussians& resident) {
  VulkanDensifyAccumulateConstants constants;
  constants.count = static_cast<std::uint32_t>(shape.count);
  constants.half_width = 0.5f * static_cast<float>(settings.image_width());
  constants.half_height = 0.5f * static_cast<float>(settings.image_height());
  constants.entry_capacity = static_cast<std::uint32_t>(std::max(frame.tile_entry_count(), 0));
  recording.Dispatch(densify_gradients_,
                     {{buffers.mean_pixels, kRead_},
                      {buffers.sorted_slots, kRead_},
                      {resident.densify(), kReadWrite_},
                      {frame.device_counts(), kRead_}},
                     &constants, sizeof(constants),
                     SplatRasterParameterCalculator::CalculateGroupCount(
                         shape.rows, SplatDensifyKernels::kLineWorkgroupSize_));
}

domain::frame::CameraPoseVector SplatBackwardPassWithVulkan::SumCameraPoseGroups(
    vulkan::VulkanBuffer& pose_sums, std::size_t group_count) {
  std::vector<float> pose_values(kPoseTerms_ * group_count);
  pose_sums.Read(pose_values.data(), pose_values.size() * sizeof(float));
  Eigen::Matrix<double, kPoseTerms_, 1> camera_pose_sum =
      Eigen::Matrix<double, kPoseTerms_, 1>::Zero();
  for (std::size_t group = 0; group < group_count; ++group) {
    for (int term = 0; term < kPoseTerms_; ++term) {
      camera_pose_sum(term) +=
          static_cast<double>(pose_values[static_cast<std::size_t>(kPoseTerms_) * group +
                                          static_cast<std::size_t>(term)]);
    }
  }
  return camera_pose_sum.cast<float>();
}

}  // namespace phase::infrastructure::splat
