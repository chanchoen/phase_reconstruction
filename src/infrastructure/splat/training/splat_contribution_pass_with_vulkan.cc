#include "infrastructure/splat/training/splat_contribution_pass_with_vulkan.h"

#include <algorithm>
#include <stdexcept>

#include "infrastructure/splat/training/splat_raster_kernels.h"
#include "infrastructure/splat/training/splat_raster_parameter_calculator.h"

namespace phase::infrastructure::splat {

SplatContributionPassWithVulkan::SplatContributionPassWithVulkan(
    vulkan::VulkanDevice& device, SplatRasterResourcesWithVulkan& resources)
    : device_(device),
      resources_(resources),
      contributions_(
          device, SplatRasterKernels::Description("composite_splat_contributions",
                                                  SplatRasterKernels::CompositeSplatContributions(),
                                                  {0, 1, 2, 3, 4, 5, 6, 7, 8, 9},
                                                  sizeof(VulkanContributionPushConstants),
                                                  {SplatRasterKernels::kImageWorkgroupSize_,
                                                   SplatRasterKernels::kImageWorkgroupSize_})) {}

domain::splat::SplatContributions SplatContributionPassWithVulkan::Run(
    SplatPreparationPassWithVulkan& prepared, const domain::splat::RenderSettings& settings,
    Eigen::Index gaussian_count,
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
    const domain::splat::SplatContributionRowData& row_data, std::size_t weight_bytes_bound) {
  ValidateInputs(prepared, settings, gaussian_count, label_image, row_data);
  domain::splat::SplatContributions result =
      AllocateContributions(settings, gaussian_count, label_image, row_data);
  const std::size_t splat_count =
      static_cast<std::size_t>(std::max(prepared.device_frame().splat_count(), 0));
  if (splat_count == 0) {
    return result;
  }
  const ContributionPlan plan = PlanContributions(settings, gaussian_count, label_image, row_data,
                                                  splat_count, weight_bytes_bound);
  ContributionBuffers buffers = AcquireBuffers(plan);
  std::vector<std::int32_t> sorted_indices(plan.has_labels ? plan.splat_count : 0);
  const std::size_t label_count = plan.label_slots.labels().size();
  SplatContributionLabelChunk chunk;
  do {
    chunk.set_slot_count(std::min(chunk.first_slot() + plan.chunk_slot_count, label_count) -
                         chunk.first_slot());
    AcquireWeights(plan, chunk, &buffers);
    RecordChunk(prepared, settings, plan, row_data, buffers, chunk);
    ReadChunk(plan, buffers, chunk, &sorted_indices, &result);
    chunk.set_first_slot(chunk.first_slot() + chunk.slot_count());
  } while (chunk.first_slot() < label_count);
  return result;
}

void SplatContributionPassWithVulkan::ValidateInputs(
    SplatPreparationPassWithVulkan& prepared, const domain::splat::RenderSettings& settings,
    Eigen::Index gaussian_count,
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
    const domain::splat::SplatContributionRowData& row_data) {
  SplatRasterParameterCalculator::ValidateFrameSize(prepared.device_frame(), settings);
  if (label_image.size() > 0 && (label_image.rows() != settings.image_height() ||
                                 label_image.cols() != settings.image_width())) {
    throw std::invalid_argument("The label image does not match the render size.");
  }
  if (row_data.HasRowLabels() && row_data.row_labels().size() != gaussian_count) {
    throw std::invalid_argument("The row labels do not have one value per Gaussian.");
  }
  if (row_data.HasRayFrames() && row_data.ray_frames().rows() != gaussian_count) {
    throw std::invalid_argument("The ray frames do not have one row per Gaussian.");
  }
}

domain::splat::SplatContributions SplatContributionPassWithVulkan::AllocateContributions(
    const domain::splat::RenderSettings& settings, Eigen::Index gaussian_count,
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
    const domain::splat::SplatContributionRowData& row_data) {
  domain::splat::SplatContributions result;
  result.alpha() = Eigen::MatrixXf::Zero(settings.image_height(), settings.image_width());
  result.expected_depth() = Eigen::MatrixXf::Zero(settings.image_height(), settings.image_width());
  if (row_data.HasRayFrames()) {
    result.ray_median_depth() =
        Eigen::MatrixXf::Zero(settings.image_height(), settings.image_width());
  }
  if (row_data.HasRowLabels()) {
    result.dominant_label() =
        Eigen::MatrixXi::Zero(settings.image_height(), settings.image_width());
    result.dominant_weight() =
        Eigen::MatrixXf::Zero(settings.image_height(), settings.image_width());
  }
  if (label_image.size() > 0) {
    result.label_weights().resize(static_cast<std::size_t>(gaussian_count));
    result.total_weight() = Eigen::VectorXf::Zero(gaussian_count);
  }
  return result;
}

SplatContributionPassWithVulkan::ContributionPlan
SplatContributionPassWithVulkan::PlanContributions(
    const domain::splat::RenderSettings& settings, Eigen::Index gaussian_count,
    const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
    const domain::splat::SplatContributionRowData& row_data, std::size_t splat_count,
    std::size_t weight_bytes_bound) const {
  ContributionPlan plan;
  plan.has_labels = label_image.size() > 0;
  plan.has_ray_frames = row_data.HasRayFrames();
  plan.has_row_labels = row_data.HasRowLabels();
  if (plan.has_ray_frames) {
    plan.ray_intrinsics = row_data.ray_intrinsics();
  }
  plan.plane_size = static_cast<std::size_t>(settings.image_width()) *
                    static_cast<std::size_t>(settings.image_height());
  plan.gaussian_count = static_cast<std::size_t>(gaussian_count);
  plan.splat_count = splat_count;
  if (plan.has_labels) {
    plan.label_slots = SplatContributionLabelCalculator::CalculateSlots(label_image);
  }
  plan.counter_bytes_per_slot = splat_count * 2 * sizeof(std::uint32_t);
  const std::size_t buffer_range = device_.handles().limits().maxStorageBufferRange;
  if (plan.has_labels && plan.counter_bytes_per_slot > buffer_range) {
    throw std::invalid_argument("Too many splats for the Vulkan contributions pass.");
  }
  plan.chunk_slot_count =
      plan.has_labels ? SplatContributionLabelCalculator::CalculateChunkSlotCount(
                            plan.label_slots.labels().size(),
                            std::min(weight_bytes_bound, buffer_range), plan.counter_bytes_per_slot)
                      : 0;
  return plan;
}

SplatContributionPassWithVulkan::ContributionBuffers
SplatContributionPassWithVulkan::AcquireBuffers(const ContributionPlan& plan) {
  ContributionBuffers buffers;
  buffers.depth_bytes = kPixelPlaneCount_ * plan.plane_size * sizeof(float);
  buffers.depth = &resources_.Buffer(Resources::kContributionDepth, buffers.depth_bytes);
  buffers.depth_readback =
      &resources_.Buffer(Resources::kContributionDepthReadback, buffers.depth_bytes);
  buffers.label_slots = &resources_.Buffer(
      Resources::kLabelSlots,
      plan.has_labels ? plan.plane_size * sizeof(std::int32_t) : sizeof(std::int32_t));
  buffers.ray_frames = &resources_.Buffer(
      Resources::kRayFrames, plan.has_ray_frames ? std::max<std::size_t>(plan.gaussian_count, 1) *
                                                       kRayFrameSize_ * sizeof(float)
                                                 : sizeof(float));
  buffers.row_labels = &resources_.Buffer(
      Resources::kRowLabels,
      plan.has_row_labels ? std::max<std::size_t>(plan.gaussian_count, 1) * sizeof(std::int32_t)
                          : sizeof(std::int32_t));
  buffers.index_bytes = plan.splat_count * sizeof(std::int32_t);
  buffers.index_readback = &resources_.Buffer(Resources::kSortedIndexReadback, buffers.index_bytes);
  return buffers;
}

void SplatContributionPassWithVulkan::AcquireWeights(const ContributionPlan& plan,
                                                     const SplatContributionLabelChunk& chunk,
                                                     ContributionBuffers* buffers) {
  buffers->weight_bytes = std::max<std::size_t>(plan.counter_bytes_per_slot * chunk.slot_count(),
                                                sizeof(std::uint32_t));
  buffers->weights = &resources_.Buffer(Resources::kContributionWeights, buffers->weight_bytes);
  buffers->weight_readback =
      &resources_.Buffer(Resources::kContributionWeightReadback, buffers->weight_bytes);
}

void SplatContributionPassWithVulkan::RecordChunk(
    SplatPreparationPassWithVulkan& prepared, const domain::splat::RenderSettings& settings,
    const ContributionPlan& plan, const domain::splat::SplatContributionRowData& row_data,
    const ContributionBuffers& buffers, const SplatContributionLabelChunk& chunk) {
  const int band_count = prepared.band_count();
  for (int band = 0; band < band_count; ++band) {
    prepared.BinBand(band);
    const VulkanSplatDeviceFrame& frame = prepared.device_frame();
    RequireTileLists(frame);
    vulkan::VulkanComputeRecording recording(device_, resources_.frames(), resources_.uploads());
    if (band == 0) {
      RecordChunkStart(recording, plan, row_data, buffers, chunk);
    }
    RecordBand(recording, frame, settings, plan, buffers, chunk);
    if (band + 1 == band_count) {
      RecordReadbacks(recording, frame, plan, buffers, chunk);
    }
    recording.SubmitAndWait();
  }
}

void SplatContributionPassWithVulkan::RequireTileLists(const VulkanSplatDeviceFrame& frame) {
  if (frame.tile_offsets() == nullptr || frame.tile_splats() == nullptr ||
      frame.sorted_depths() == nullptr || frame.sorted_indices() == nullptr) {
    throw std::runtime_error("The prepared splat frame has no tile lists.");
  }
}

void SplatContributionPassWithVulkan::RecordChunkStart(
    vulkan::VulkanComputeRecording& recording, const ContributionPlan& plan,
    const domain::splat::SplatContributionRowData& row_data, const ContributionBuffers& buffers,
    const SplatContributionLabelChunk& chunk) {
  recording.Fill(*buffers.weights, 0, buffers.weight_bytes);
  if (chunk.first_slot() != 0) {
    return;
  }
  if (plan.has_labels) {
    recording.Upload(*buffers.label_slots, plan.label_slots.pixel_slots().data(),
                     plan.plane_size * sizeof(std::int32_t));
  }
  RecordRowDataUpload(recording, plan, row_data, buffers);
}

void SplatContributionPassWithVulkan::RecordRowDataUpload(
    vulkan::VulkanComputeRecording& recording, const ContributionPlan& plan,
    const domain::splat::SplatContributionRowData& row_data, const ContributionBuffers& buffers) {
  if (plan.has_row_labels) {
    recording.Upload(*buffers.row_labels, row_data.row_labels().data(),
                     plan.gaussian_count * sizeof(std::int32_t));
  }
  if (plan.has_ray_frames) {
    recording.Upload(*buffers.ray_frames, row_data.ray_frames().data(),
                     plan.gaussian_count * kRayFrameSize_ * sizeof(float));
  }
}

void SplatContributionPassWithVulkan::RecordBand(vulkan::VulkanComputeRecording& recording,
                                                 const VulkanSplatDeviceFrame& frame,
                                                 const domain::splat::RenderSettings& settings,
                                                 const ContributionPlan& plan,
                                                 const ContributionBuffers& buffers,
                                                 const SplatContributionLabelChunk& chunk) {
  const int pixel_rows = SplatRasterParameterCalculator::CalculateBandPixelRows(frame, settings);
  if (pixel_rows <= 0) {
    return;
  }
  VulkanContributionPushConstants constants{};
  constants.parameters =
      SplatRasterParameterCalculator::CalculateCompositingParameters(settings, frame);
  constants.tile_row_begin = frame.band_row_begin();
  constants.tile_row_end = frame.band_row_end();
  constants.label_slot_begin = static_cast<std::int32_t>(chunk.first_slot());
  constants.label_slot_end = static_cast<std::int32_t>(chunk.first_slot() + chunk.slot_count());
  constants.has_ray_frames = plan.has_ray_frames ? 1 : 0;
  constants.ray_fx = plan.ray_intrinsics(0);
  constants.ray_fy = plan.ray_intrinsics(1);
  constants.ray_cx = plan.ray_intrinsics(2);
  constants.ray_cy = plan.ray_intrinsics(3);
  constants.has_row_labels = plan.has_row_labels ? 1 : 0;
  recording.Dispatch(
      contributions_,
      {{frame.sorted_splats(), kRead_},
       {frame.sorted_depths(), kRead_},
       {frame.tile_offsets(), kRead_},
       {frame.tile_splats(), kRead_},
       {buffers.label_slots, kRead_},
       {buffers.depth, kWrite_},
       {buffers.weights, kReadWrite_},
       {frame.sorted_indices(), kRead_},
       {buffers.ray_frames, kRead_},
       {buffers.row_labels, kRead_}},
      &constants, sizeof(constants),
      SplatRasterParameterCalculator::CalculateGroupCount(
          static_cast<std::size_t>(settings.image_width()),
          SplatRasterKernels::kImageWorkgroupSize_),
      SplatRasterParameterCalculator::CalculateGroupCount(
          static_cast<std::size_t>(pixel_rows), SplatRasterKernels::kImageWorkgroupSize_));
}

void SplatContributionPassWithVulkan::RecordReadbacks(vulkan::VulkanComputeRecording& recording,
                                                      const VulkanSplatDeviceFrame& frame,
                                                      const ContributionPlan& plan,
                                                      const ContributionBuffers& buffers,
                                                      const SplatContributionLabelChunk& chunk) {
  if (chunk.first_slot() == 0) {
    recording.Copy(*buffers.depth, *buffers.depth_readback, buffers.depth_bytes);
    recording.MakeHostReadable(*buffers.depth_readback);
    if (plan.has_labels) {
      recording.Copy(*frame.sorted_indices(), *buffers.index_readback, buffers.index_bytes);
      recording.MakeHostReadable(*buffers.index_readback);
    }
  }
  if (plan.has_labels) {
    recording.Copy(*buffers.weights, *buffers.weight_readback, buffers.weight_bytes);
    recording.MakeHostReadable(*buffers.weight_readback);
  }
}

void SplatContributionPassWithVulkan::ReadChunk(const ContributionPlan& plan,
                                                const ContributionBuffers& buffers,
                                                const SplatContributionLabelChunk& chunk,
                                                std::vector<std::int32_t>* sorted_indices,
                                                domain::splat::SplatContributions* result) {
  const std::size_t plane_bytes = plan.plane_size * sizeof(float);
  if (chunk.first_slot() == 0) {
    buffers.depth_readback->Read(result->alpha().data(), plane_bytes, kAlphaPlane_ * plane_bytes);
    buffers.depth_readback->Read(result->expected_depth().data(), plane_bytes,
                                 kExpectedDepthPlane_ * plane_bytes);
    if (plan.has_ray_frames) {
      buffers.depth_readback->Read(result->ray_median_depth().data(), plane_bytes,
                                   kRayMedianDepthPlane_ * plane_bytes);
    }
    if (plan.has_row_labels) {
      Eigen::MatrixXf dominant_label(result->dominant_weight().rows(),
                                     result->dominant_weight().cols());
      buffers.depth_readback->Read(dominant_label.data(), plane_bytes,
                                   kDominantLabelPlane_ * plane_bytes);
      result->dominant_label() = dominant_label.cast<int>();
      buffers.depth_readback->Read(result->dominant_weight().data(), plane_bytes,
                                   kDominantWeightPlane_ * plane_bytes);
    }
    if (plan.has_labels) {
      buffers.index_readback->Read(sorted_indices->data(), buffers.index_bytes);
    }
  }
  if (!plan.has_labels) {
    return;
  }
  std::vector<std::uint32_t> counters(buffers.weight_bytes / sizeof(std::uint32_t));
  buffers.weight_readback->Read(counters.data(), buffers.weight_bytes);
  SplatContributionLabelCalculator::AccumulateWeights(counters, *sorted_indices,
                                                      plan.label_slots.labels(), chunk, result);
}

}  // namespace phase::infrastructure::splat
