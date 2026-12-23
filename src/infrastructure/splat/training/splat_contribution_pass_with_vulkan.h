#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_CONTRIBUTION_PASS_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_CONTRIBUTION_PASS_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "domain/splat/render_settings.h"
#include "domain/splat/splat_contribution_row_data.h"
#include "domain/splat/splat_contributions.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"
#include "infrastructure/splat/shaders/common/splat_contribution_layout.h"
#include "infrastructure/splat/training/splat_contribution_label_calculator.h"
#include "infrastructure/splat/training/splat_raster_resources_with_vulkan.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/render_graph/vulkan_resource_access_converter.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {

class SplatContributionPassWithVulkan {
 public:
  SplatContributionPassWithVulkan(vulkan::VulkanDevice& device,
                                  SplatRasterResourcesWithVulkan& resources);
  SplatContributionPassWithVulkan(const SplatContributionPassWithVulkan&) = delete;
  SplatContributionPassWithVulkan& operator=(const SplatContributionPassWithVulkan&) = delete;

  domain::splat::SplatContributions Run(
      SplatPreparationPassWithVulkan& prepared, const domain::splat::RenderSettings& settings,
      Eigen::Index gaussian_count,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data, std::size_t weight_bytes_bound);

 private:
  using Resources = SplatRasterResourcesWithVulkan;

  struct ContributionPlan {
    bool has_labels = false;
    bool has_ray_frames = false;
    bool has_row_labels = false;
    Eigen::Vector4f ray_intrinsics = Eigen::Vector4f::Ones();
    std::size_t plane_size = 0;
    std::size_t gaussian_count = 0;
    std::size_t splat_count = 0;
    std::size_t counter_bytes_per_slot = 0;
    std::size_t chunk_slot_count = 0;
    SplatContributionLabelSlots label_slots;
  };

  struct ContributionBuffers {
    std::size_t depth_bytes = 0;
    const vulkan::VulkanBuffer* depth = nullptr;
    vulkan::VulkanBuffer* depth_readback = nullptr;
    vulkan::VulkanBuffer* label_slots = nullptr;
    vulkan::VulkanBuffer* ray_frames = nullptr;
    vulkan::VulkanBuffer* row_labels = nullptr;
    std::size_t index_bytes = 0;
    vulkan::VulkanBuffer* index_readback = nullptr;
    std::size_t weight_bytes = 0;
    const vulkan::VulkanBuffer* weights = nullptr;
    vulkan::VulkanBuffer* weight_readback = nullptr;
  };

  static constexpr std::size_t kPixelPlaneCount_ = PHASE_SPLAT_CONTRIBUTION_PLANE_COUNT;
  static constexpr std::size_t kAlphaPlane_ = PHASE_SPLAT_CONTRIBUTION_ALPHA_PLANE;
  static constexpr std::size_t kExpectedDepthPlane_ = PHASE_SPLAT_CONTRIBUTION_EXPECTED_DEPTH_PLANE;
  static constexpr std::size_t kRayMedianDepthPlane_ =
      PHASE_SPLAT_CONTRIBUTION_RAY_MEDIAN_DEPTH_PLANE;
  static constexpr std::size_t kDominantLabelPlane_ = PHASE_SPLAT_CONTRIBUTION_DOMINANT_LABEL_PLANE;
  static constexpr std::size_t kDominantWeightPlane_ =
      PHASE_SPLAT_CONTRIBUTION_DOMINANT_WEIGHT_PLANE;
  static constexpr std::size_t kRayFrameSize_ =
      domain::splat::SplatContributionRowData::kRayFrameSize_;
  static_assert(PHASE_SPLAT_RAY_FRAME_SIZE ==
                    domain::splat::SplatContributionRowData::kRayFrameSize_,
                "The shader's ray frame size must match the row data.");
  static constexpr vulkan::VulkanResourceAccess kRead_ = vulkan::VulkanResourceAccess::kComputeRead;
  static constexpr vulkan::VulkanResourceAccess kWrite_ =
      vulkan::VulkanResourceAccess::kComputeWrite;
  static constexpr vulkan::VulkanResourceAccess kReadWrite_ =
      vulkan::VulkanResourceAccess::kComputeReadWrite;

  static void ValidateInputs(
      SplatPreparationPassWithVulkan& prepared, const domain::splat::RenderSettings& settings,
      Eigen::Index gaussian_count,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data);
  static domain::splat::SplatContributions AllocateContributions(
      const domain::splat::RenderSettings& settings, Eigen::Index gaussian_count,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data);
  ContributionPlan PlanContributions(
      const domain::splat::RenderSettings& settings, Eigen::Index gaussian_count,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data, std::size_t splat_count,
      std::size_t weight_bytes_bound) const;
  ContributionBuffers AcquireBuffers(const ContributionPlan& plan);
  void AcquireWeights(const ContributionPlan& plan, const SplatContributionLabelChunk& chunk,
                      ContributionBuffers* buffers);
  void RecordChunk(SplatPreparationPassWithVulkan& prepared,
                   const domain::splat::RenderSettings& settings, const ContributionPlan& plan,
                   const domain::splat::SplatContributionRowData& row_data,
                   const ContributionBuffers& buffers, const SplatContributionLabelChunk& chunk);
  static void RequireTileLists(const VulkanSplatDeviceFrame& frame);
  static void RecordChunkStart(vulkan::VulkanComputeRecording& recording,
                               const ContributionPlan& plan,
                               const domain::splat::SplatContributionRowData& row_data,
                               const ContributionBuffers& buffers,
                               const SplatContributionLabelChunk& chunk);
  static void RecordRowDataUpload(vulkan::VulkanComputeRecording& recording,
                                  const ContributionPlan& plan,
                                  const domain::splat::SplatContributionRowData& row_data,
                                  const ContributionBuffers& buffers);
  void RecordBand(vulkan::VulkanComputeRecording& recording, const VulkanSplatDeviceFrame& frame,
                  const domain::splat::RenderSettings& settings, const ContributionPlan& plan,
                  const ContributionBuffers& buffers, const SplatContributionLabelChunk& chunk);
  static void RecordReadbacks(vulkan::VulkanComputeRecording& recording,
                              const VulkanSplatDeviceFrame& frame, const ContributionPlan& plan,
                              const ContributionBuffers& buffers,
                              const SplatContributionLabelChunk& chunk);
  static void ReadChunk(const ContributionPlan& plan, const ContributionBuffers& buffers,
                        const SplatContributionLabelChunk& chunk,
                        std::vector<std::int32_t>* sorted_indices,
                        domain::splat::SplatContributions* result);

  vulkan::VulkanDevice& device_;
  SplatRasterResourcesWithVulkan& resources_;
  vulkan::VulkanComputeKernel contributions_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_CONTRIBUTION_PASS_WITH_VULKAN_H_
