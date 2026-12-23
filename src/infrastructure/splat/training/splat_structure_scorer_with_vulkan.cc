#include "infrastructure/splat/training/splat_structure_scorer_with_vulkan.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

namespace phase::infrastructure::splat {

SplatStructureScorerWithVulkan::SplatStructureScorerWithVulkan(vulkan::VulkanDevice& device)
    : device_(device),
      field_(device, {"structure_field",
                      SplatDensifyKernels::StructureField(),
                      {0, 1},
                      sizeof(VulkanStructureFieldConstants),
                      {SplatDensifyKernels::kImageWorkgroupWidth_,
                       SplatDensifyKernels::kImageWorkgroupHeight_}}),
      score_(device, {"score_structure",
                      SplatDensifyKernels::ScoreStructure(),
                      {0, 1, 2, 3, 4},
                      sizeof(VulkanStructureScoreConstants),
                      {}}),
      buffers_(device.allocator(), WorkSlots(), "structure field",
               [&device](vulkan::VulkanBuffer&& buffer) { device.Retire(std::move(buffer)); }),
      frames_(device.queue(), 1),
      uploads_(device.allocator(), vulkan::VulkanMemoryKind::kHostUpload) {}

void SplatStructureScorerWithVulkan::Run(const vulkan::VulkanBuffer& target_planes,
                                         std::uint32_t first_target_plane, int rows, int cols,
                                         const VulkanResidentGaussians& resident,
                                         const vulkan::VulkanBuffer& mean_pixels,
                                         const vulkan::VulkanBuffer& sorted_slots,
                                         const domain::frame::PinholeCamera& camera,
                                         const domain::splat::RenderSettings& settings) {
  if (rows <= 0 || cols <= 0 || resident.parameters() == nullptr || resident.densify() == nullptr ||
      resident.count() <= 0) {
    throw std::invalid_argument("Structure scoring needs a target and resident statistics.");
  }
  rows_ = rows;
  cols_ = cols;
  target_planes_ = &target_planes;
  const std::size_t pixel_count = static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols);
  work_ = &buffers_.Acquire(0, kPlaneCount * pixel_count * sizeof(float));
  vulkan::VulkanComputeRecording recording(device_, frames_, uploads_);
  RecordField(recording, first_target_plane);
  RecordScore(recording, resident, mean_pixels, sorted_slots, camera, settings);
  recording.Submit();
}

std::vector<vulkan::VulkanBufferPoolSlot> SplatStructureScorerWithVulkan::WorkSlots() {
  return {{VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, vulkan::VulkanMemoryKind::kDeviceLocal}};
}

SplatStructureScorerWithVulkan::~SplatStructureScorerWithVulkan() {
  try {
    frames_.WaitAll();
  } catch (...) {}
}

void SplatStructureScorerWithVulkan::RecordStep(vulkan::VulkanComputeRecording& recording,
                                                VulkanStructureFieldConstants constants) {
  constants.rows = rows_;
  constants.cols = cols_;
  using Access = vulkan::VulkanResourceAccess;
  recording.Dispatch(
      field_, {{target_planes_, Access::kComputeRead}, {work_, Access::kComputeReadWrite}},
      &constants, sizeof(constants),
      vulkan::VulkanComputePipeline::GroupCount(static_cast<std::uint64_t>(rows_),
                                                SplatDensifyKernels::kImageWorkgroupWidth_),
      vulkan::VulkanComputePipeline::GroupCount(static_cast<std::uint64_t>(cols_),
                                                SplatDensifyKernels::kImageWorkgroupHeight_));
}

void SplatStructureScorerWithVulkan::RecordBlur(vulkan::VulkanComputeRecording& recording,
                                                std::uint32_t source, std::uint32_t destination,
                                                std::uint32_t channels, float sigma) {
  VulkanStructureFieldConstants constants{};
  constants.channels = channels;
  constants.sigma = sigma;
  constants.radius = static_cast<std::int32_t>(kKernelTruncation_ * sigma + 0.5f);
  constants.mode = kBlurRowsMode_;
  constants.source_plane = source;
  constants.destination_plane = kScratch;
  RecordStep(recording, constants);
  constants.mode = kBlurColumnsMode_;
  constants.source_plane = kScratch;
  constants.destination_plane = destination;
  RecordStep(recording, constants);
}

void SplatStructureScorerWithVulkan::RecordField(vulkan::VulkanComputeRecording& recording,
                                                 std::uint32_t first_target_plane) {
  VulkanStructureFieldConstants copy{};
  copy.mode = kCopyTargetMode_;
  copy.source_plane = first_target_plane;
  copy.destination_plane = kImageA;
  RecordStep(recording, copy);
  RecordBlur(recording, kImageA, kImageB, 3, kBaseSigma_);
  VulkanStructureFieldConstants sobel{};
  sobel.mode = kSobelTensorMode_;
  sobel.source_plane = kImageB;
  sobel.destination_plane = kBase;
  RecordStep(recording, sobel);
  RecordBlur(recording, kBase, kBase, 3, 1.0f);
  VulkanStructureFieldConstants clear{};
  clear.mode = kClearMode_;
  clear.destination_plane = kAccumulator;
  clear.channels = kAccumulatorChannelCount_;
  RecordStep(recording, clear);
  std::uint32_t current = kImageA;
  float accumulated_sigma = 0.0f;
  for (int level = 0; level < kLevelCount_; ++level) {
    const float sigma = std::pow(kBaseSigma_, static_cast<float>(level));
    const float increment =
        std::sqrt(std::max(kMinVariance_, sigma * sigma - accumulated_sigma * accumulated_sigma));
    const std::uint32_t following = current == kImageA ? kImageB : kImageA;
    RecordBlur(recording, current, following, 3, increment);
    VulkanStructureFieldConstants band{};
    band.mode = kBandEnergyMode_;
    band.source_plane = current;
    band.auxiliary_plane = following;
    band.destination_plane = kBand;
    RecordStep(recording, band);
    if (level > 0) {
      RecordBlur(recording, kBand, kBand, 1, 2.0f * sigma);
    }
    RecordBlur(recording, kBase, kIntegrated, 3, kIntegrationFactor_ * sigma);
    VulkanStructureFieldConstants accumulate{};
    accumulate.mode = kAccumulateLevelMode_;
    accumulate.source_plane = kIntegrated;
    accumulate.auxiliary_plane = kBand;
    accumulate.destination_plane = kAccumulator;
    accumulate.gamma = kBandSharpness_;
    accumulate.frequency_squared = 1.0f / (sigma * sigma);
    RecordStep(recording, accumulate);
    current = following;
    accumulated_sigma = sigma;
  }
  VulkanStructureFieldConstants finalize{};
  finalize.mode = kFinalizeMode_;
  finalize.source_plane = kAccumulator;
  finalize.destination_plane = kField;
  finalize.min_energy = kMinEnergy_;
  RecordStep(recording, finalize);
}

void SplatStructureScorerWithVulkan::RecordScore(vulkan::VulkanComputeRecording& recording,
                                                 const VulkanResidentGaussians& resident,
                                                 const vulkan::VulkanBuffer& mean_pixels,
                                                 const vulkan::VulkanBuffer& sorted_slots,
                                                 const domain::frame::PinholeCamera& camera,
                                                 const domain::splat::RenderSettings& settings) {
  VulkanStructureScoreConstants constants{};
  constants.count = static_cast<std::uint32_t>(resident.count());
  constants.rows = rows_;
  constants.cols = cols_;
  constants.field_plane = kField;
  constants.fx = camera.fx();
  constants.fy = camera.fy();
  constants.cx = camera.cx();
  constants.cy = camera.cy();
  const Eigen::Matrix3f& rotation = camera.rotation_camera_from_world();
  const Eigen::Vector3f& translation = camera.translation_camera_from_world();
  for (int row = 0; row < 3; ++row) {
    for (int column = 0; column < 3; ++column) {
      constants.rotation[3 * row + column] = rotation(row, column);
    }
    constants.translation[row] = translation(row);
  }
  constants.min_opacity = settings.structure_min_opacity();
  constants.gradient_threshold = settings.structure_view_gradient();
  constants.seed = settings.structure_seed();
  using Access = vulkan::VulkanResourceAccess;
  recording.Dispatch(
      score_,
      {{resident.parameters(), Access::kComputeRead},
       {&mean_pixels, Access::kComputeRead},
       {&sorted_slots, Access::kComputeRead},
       {work_, Access::kComputeRead},
       {resident.densify(), Access::kComputeReadWrite}},
      &constants, sizeof(constants),
      vulkan::VulkanComputePipeline::GroupCount(static_cast<std::uint64_t>(resident.count()),
                                                SplatDensifyKernels::kLineWorkgroupSize_));
}

}  // namespace phase::infrastructure::splat
