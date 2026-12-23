#include "infrastructure/splat/preparation/splat_projection_pass_with_vulkan.h"

#include "infrastructure/splat/preparation/splat_gpu_types.h"
#include "infrastructure/splat/preparation/splat_preparation_dispatch_calculator.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"

namespace phase::infrastructure::splat {

SplatProjectionPassWithVulkan::SplatProjectionPassWithVulkan(vulkan::VulkanDevice& device)
    : device_(device),
      project_(device, SplatPreparationKernels::GroupDescription(
                           "project_gaussians", SplatPreparationKernels::ProjectGaussians(),
                           {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}, 0)),
      count_(device, SplatPreparationKernels::GroupDescription(
                         "count_projected_splats", SplatPreparationKernels::CountProjectedSplats(),
                         {0, 1}, sizeof(VulkanCountParameters))) {}

void SplatProjectionPassWithVulkan::Record(vulkan::VulkanComputeRecording& recording,
                                           SplatPreparationResourcesWithVulkan& resources,
                                           const SplatProjectionRequest& request,
                                           const vulkan::VulkanBuffer& device_counts) {
  const Outputs outputs = AcquireOutputs(resources, request);
  if (request.gaussian_count() == 0) {
    recording.Fill(device_counts, 0, SplatPreparationKernels::kDeviceCountBytes_);
    return;
  }
  RecordProjection(recording, resources, request, outputs);
  RecordDeviceCounts(recording, request, outputs, device_counts);
}

SplatProjectionPassWithVulkan::Outputs SplatProjectionPassWithVulkan::AcquireOutputs(
    SplatPreparationResourcesWithVulkan& resources, const SplatProjectionRequest& request) {
  using Resources = SplatPreparationResourcesWithVulkan;
  const std::size_t count = request.gaussian_count();
  Outputs outputs;
  outputs.projected = &resources.Buffer(Resources::kProjected, count * sizeof(GpuSplat));
  outputs.depths = &resources.Buffer(Resources::kDepths, count * sizeof(float));
  outputs.compensations = &resources.Buffer(Resources::kCompensations, count * sizeof(float));
  outputs.tile_counts = &resources.Buffer(Resources::kTileCounts, count * sizeof(std::uint32_t));
  outputs.visible_offsets =
      &resources.Buffer(Resources::kVisibleOffsets, count * sizeof(std::uint32_t));
  outputs.block_sums = &resources.Buffer(
      Resources::kBlockSums, kBlockSumsPerGroup_ * request.group_count() * sizeof(std::uint32_t));
  outputs.parameters = &resources.Buffer(Resources::kParameters, sizeof(request.parameters()));
  if (request.drawn_pages() != nullptr && !request.drawn_pages()->empty()) {
    outputs.drawn_pages = &resources.Buffer(Resources::kDrawnPages,
                                            request.drawn_pages()->size() * sizeof(std::uint32_t));
    outputs.drawn_page_fades = &resources.Buffer(Resources::kDrawnPageFades,
                                                 request.drawn_pages()->size() * sizeof(float));
  }
  if (request.entities() != nullptr && !request.entities()->empty() &&
      request.row_entities() != nullptr) {
    outputs.entities = &resources.Buffer(Resources::kEntities,
                                         request.entities()->size() * sizeof(GpuSplatEntity));
  }
  return outputs;
}

void SplatProjectionPassWithVulkan::RecordProjection(vulkan::VulkanComputeRecording& recording,
                                                     SplatPreparationResourcesWithVulkan& resources,
                                                     const SplatProjectionRequest& request,
                                                     const Outputs& outputs) {
  const vulkan::VulkanBuffer& gaussians = AcquireGaussians(resources, request);
  const vulkan::VulkanBuffer* unused = outputs.parameters;
  const vulkan::VulkanBuffer* drawn_pages =
      outputs.drawn_pages != nullptr ? outputs.drawn_pages : unused;
  const vulkan::VulkanBuffer* drawn_page_fades =
      outputs.drawn_page_fades != nullptr ? outputs.drawn_page_fades : unused;
  const bool has_entities = outputs.entities != nullptr;
  const vulkan::VulkanBuffer* row_entities = has_entities ? request.row_entities() : unused;
  const vulkan::VulkanBuffer* entities = has_entities ? outputs.entities : unused;
  const vulkan::VulkanBuffer* smoothing =
      request.smoothing() != nullptr ? request.smoothing() : unused;
  recording.Upload(*outputs.parameters, &request.parameters(), sizeof(request.parameters()));
  if (outputs.drawn_pages != nullptr) {
    recording.Upload(*outputs.drawn_pages, request.drawn_pages()->data(),
                     request.drawn_pages()->size() * sizeof(std::uint32_t));
    const std::vector<float> full(request.drawn_pages()->size(), 1.0f);
    const std::vector<float>& fades =
        request.drawn_page_fades() != nullptr &&
                request.drawn_page_fades()->size() == request.drawn_pages()->size()
            ? *request.drawn_page_fades()
            : full;
    recording.Upload(*outputs.drawn_page_fades, fades.data(), fades.size() * sizeof(float));
  }
  if (has_entities) {
    recording.Upload(*outputs.entities, request.entities()->data(),
                     request.entities()->size() * sizeof(GpuSplatEntity));
  }
  recording.Dispatch(
      project_,
      {{&gaussians, kRead_},
       {outputs.parameters, kRead_},
       {outputs.projected, kWrite_},
       {outputs.depths, kWrite_},
       {outputs.compensations, kWrite_},
       {outputs.tile_counts, kWrite_},
       {outputs.block_sums, kWrite_},
       {outputs.visible_offsets, kWrite_},
       {drawn_pages, kRead_},
       {row_entities, kRead_},
       {entities, kRead_},
       {drawn_page_fades, kRead_},
       {smoothing, kRead_}},
      nullptr, 0, SplatPreparationDispatchCalculator::CalculateBlockGroups(request.group_count()));
}

void SplatProjectionPassWithVulkan::RecordDeviceCounts(vulkan::VulkanComputeRecording& recording,
                                                       const SplatProjectionRequest& request,
                                                       const Outputs& outputs,
                                                       const vulkan::VulkanBuffer& device_counts) {
  const VulkanCountParameters parameters{
      SplatPreparationDispatchCalculator::CalculateBlockGroups(request.group_count())};
  recording.Dispatch(count_, {{outputs.block_sums, kRead_}, {&device_counts, kWrite_}}, &parameters,
                     sizeof(parameters), 1);
}

const vulkan::VulkanBuffer& SplatProjectionPassWithVulkan::AcquireGaussians(
    SplatPreparationResourcesWithVulkan& resources, const SplatProjectionRequest& request) {
  return request.external_gaussians() != nullptr
             ? *request.external_gaussians()
             : resources.Buffer(SplatPreparationResourcesWithVulkan::kGaussians,
                                request.gaussian_bytes());
}

const VulkanPreprocessingParameters& SplatProjectionRequest::parameters() const {
  return parameters_;
}

VulkanPreprocessingParameters& SplatProjectionRequest::parameters() {
  return parameters_;
}

void SplatProjectionRequest::set_parameters(const VulkanPreprocessingParameters& parameters) {
  parameters_ = parameters;
}

std::size_t SplatProjectionRequest::gaussian_count() const {
  return gaussian_count_;
}

void SplatProjectionRequest::set_gaussian_count(std::size_t gaussian_count) {
  gaussian_count_ = gaussian_count;
}

std::size_t SplatProjectionRequest::group_count() const {
  return group_count_;
}

void SplatProjectionRequest::set_group_count(std::size_t group_count) {
  group_count_ = group_count;
}

const vulkan::VulkanBuffer* SplatProjectionRequest::external_gaussians() const {
  return external_gaussians_;
}

void SplatProjectionRequest::set_external_gaussians(
    const vulkan::VulkanBuffer* external_gaussians) {
  external_gaussians_ = external_gaussians;
}

const vulkan::VulkanBuffer* SplatProjectionRequest::smoothing() const {
  return smoothing_;
}

void SplatProjectionRequest::set_smoothing(const vulkan::VulkanBuffer* smoothing) {
  smoothing_ = smoothing;
}

std::size_t SplatProjectionRequest::gaussian_bytes() const {
  return gaussian_bytes_;
}

void SplatProjectionRequest::set_gaussian_bytes(std::size_t gaussian_bytes) {
  gaussian_bytes_ = gaussian_bytes;
}

const std::vector<std::uint32_t>* SplatProjectionRequest::drawn_pages() const {
  return drawn_pages_;
}

void SplatProjectionRequest::set_drawn_pages(const std::vector<std::uint32_t>* drawn_pages) {
  drawn_pages_ = drawn_pages;
}

const std::vector<float>* SplatProjectionRequest::drawn_page_fades() const {
  return drawn_page_fades_;
}

void SplatProjectionRequest::set_drawn_page_fades(const std::vector<float>* drawn_page_fades) {
  drawn_page_fades_ = drawn_page_fades;
}

const vulkan::VulkanBuffer* SplatProjectionRequest::row_entities() const {
  return row_entities_;
}

void SplatProjectionRequest::set_row_entities(const vulkan::VulkanBuffer* row_entities) {
  row_entities_ = row_entities;
}

const std::vector<GpuSplatEntity>* SplatProjectionRequest::entities() const {
  return entities_;
}

void SplatProjectionRequest::set_entities(const std::vector<GpuSplatEntity>* entities) {
  entities_ = entities;
}

}  // namespace phase::infrastructure::splat
