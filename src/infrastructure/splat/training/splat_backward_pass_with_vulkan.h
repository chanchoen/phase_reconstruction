#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_BACKWARD_PASS_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_BACKWARD_PASS_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>

#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_gpu_types.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/splat/preparation/vulkan_splat_device_frame.h"
#include "infrastructure/splat/training/splat_raster_resources_with_vulkan.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/render_graph/vulkan_resource_access_converter.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {
struct VulkanSplatParameterGradientParameters;

class SplatBackwardPassWithVulkan {
 public:
  SplatBackwardPassWithVulkan(vulkan::VulkanDevice& device,
                              SplatRasterResourcesWithVulkan& resources);
  SplatBackwardPassWithVulkan(const SplatBackwardPassWithVulkan&) = delete;
  SplatBackwardPassWithVulkan& operator=(const SplatBackwardPassWithVulkan&) = delete;

  domain::splat::GaussianSetGradients Run(const domain::splat::GaussianSet& gaussians,
                                          const domain::frame::PinholeCamera& camera,
                                          const domain::splat::RenderSettings& settings,
                                          SplatPreparationPassWithVulkan& prepared,
                                          const VulkanResidentGaussians& resident);
  void RecordOnDevice(vulkan::VulkanComputeRecording& recording,
                      const domain::splat::GaussianSet& gaussians,
                      const domain::frame::PinholeCamera& camera,
                      const domain::splat::RenderSettings& settings,
                      SplatPreparationPassWithVulkan& prepared,
                      const VulkanResidentGaussians& resident);
  domain::frame::CameraPoseVector ReadCameraPose() const;

 private:
  using Resources = SplatRasterResourcesWithVulkan;

  struct BackwardShape {
    Eigen::Index count = 0;
    Eigen::Index sh_columns = 0;
    std::size_t rows = 0;
    std::size_t columns = 0;
    std::size_t splat_count = 0;
    std::size_t group_count = 0;
    std::size_t pixel_count = 0;
  };

  struct BackwardBuffers {
    vulkan::VulkanBuffer* parameters = nullptr;
    const vulkan::VulkanBuffer* gradients = nullptr;
    const vulkan::VulkanBuffer* mean_pixels = nullptr;
    const vulkan::VulkanBuffer* sorted_slots = nullptr;
    vulkan::VulkanBuffer* pose_sums = nullptr;
    vulkan::VulkanBuffer* image_gradient = nullptr;
    const vulkan::VulkanBuffer* screen_gradients = nullptr;
    const vulkan::VulkanBuffer* removal_costs = nullptr;
    const vulkan::VulkanBuffer* smoothing = nullptr;
  };

  struct BandBackwardBuffers {
    std::size_t band_tiles = 0;
    std::size_t first_tile = 0;
    const vulkan::VulkanBuffer* chunk_offsets = nullptr;
    const vulkan::VulkanBuffer* dispatch_arguments = nullptr;
    SplatRasterCheckpointBuffers checkpoints;
    const vulkan::VulkanBuffer* tile_entry_gradients = nullptr;
    const vulkan::VulkanBuffer* tile_entry_removal_costs = nullptr;
    bool reuses_forward_checkpoints = false;
  };

  static constexpr vulkan::VulkanResourceAccess kRead_ = vulkan::VulkanResourceAccess::kComputeRead;
  static constexpr vulkan::VulkanResourceAccess kWrite_ =
      vulkan::VulkanResourceAccess::kComputeWrite;
  static constexpr vulkan::VulkanResourceAccess kReadWrite_ =
      vulkan::VulkanResourceAccess::kComputeReadWrite;
  static constexpr std::size_t kMeanPixelColumns_ = 2;
  static constexpr int kPoseTerms_ = 6;
  static constexpr std::uint32_t kUnsortedSlot_ = 0xffffffffu;

  static void ValidateInputs(const domain::splat::GaussianSet& gaussians,
                             const domain::splat::RenderSettings& settings,
                             SplatPreparationPassWithVulkan& prepared,
                             const VulkanResidentGaussians& resident);
  static BackwardShape CalculateBackwardShape(const domain::splat::GaussianSet& gaussians,
                                              const domain::splat::RenderSettings& settings,
                                              SplatPreparationPassWithVulkan& prepared);
  void FinishEmptyBackward(const BackwardShape& shape, const VulkanResidentGaussians& resident);
  void ValidateDispatchSize(const BackwardShape& shape) const;
  static VulkanSplatParameterGradientParameters CalculateGradientParameters(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings, const BackwardShape& shape,
      const VulkanResidentGaussians& resident);
  BackwardBuffers AcquireBackwardBuffers(const BackwardShape& shape,
                                         const domain::splat::RenderSettings& settings,
                                         const VulkanResidentGaussians& resident);
  void RecordBandBackward(SplatPreparationPassWithVulkan& prepared,
                          const domain::splat::RenderSettings& settings, int band,
                          const BackwardShape& shape, const BackwardBuffers& buffers);
  void RecordBand(vulkan::VulkanComputeRecording& recording, const VulkanSplatDeviceFrame& frame,
                  const domain::splat::RenderSettings& settings, int band, int band_count,
                  const BackwardShape& shape, const BackwardBuffers& buffers);
  BandBackwardBuffers AcquireBandBuffers(const VulkanSplatDeviceFrame& frame, int band_count,
                                         bool collects_removal_cost);
  void RecordChunkCounts(vulkan::VulkanComputeRecording& recording,
                         const VulkanSplatDeviceFrame& frame,
                         const BandBackwardBuffers& band_buffers);
  void RecordCheckpoints(vulkan::VulkanComputeRecording& recording,
                         const VulkanSplatDeviceFrame& frame,
                         const GpuCompositingParameters& compositing,
                         const BandBackwardBuffers& band_buffers);
  void RecordPerChunkGradients(vulkan::VulkanComputeRecording& recording,
                               const VulkanSplatDeviceFrame& frame,
                               const GpuCompositingParameters& compositing,
                               const BackwardBuffers& buffers,
                               const BandBackwardBuffers& band_buffers);
  void RecordBandAccumulation(vulkan::VulkanComputeRecording& recording,
                              const VulkanSplatDeviceFrame& frame,
                              const GpuCompositingParameters& compositing, bool is_first_band,
                              const BackwardShape& shape, const BackwardBuffers& buffers,
                              const BandBackwardBuffers& band_buffers);
  void RecordRemovalCostAccumulation(vulkan::VulkanComputeRecording& recording,
                                     const VulkanSplatDeviceFrame& frame, bool is_first_band,
                                     const BackwardShape& shape, const BackwardBuffers& buffers,
                                     const BandBackwardBuffers& band_buffers);
  static void ClearScreenGradients(vulkan::VulkanComputeRecording& recording,
                                   const BackwardShape& shape, const BackwardBuffers& buffers);
  void RecordParameterGradientDispatches(vulkan::VulkanComputeRecording& recording,
                                         const VulkanSplatDeviceFrame& frame,
                                         const domain::splat::RenderSettings& settings,
                                         const BackwardShape& shape,
                                         const VulkanSplatParameterGradientParameters& parameters,
                                         const BackwardBuffers& buffers,
                                         const VulkanResidentGaussians& resident);
  void RecordParameterGradients(vulkan::VulkanComputeRecording& recording,
                                const VulkanSplatDeviceFrame& frame, const BackwardShape& shape,
                                const VulkanSplatParameterGradientParameters& parameters,
                                const BackwardBuffers& buffers);
  void RecordDensifyGradients(vulkan::VulkanComputeRecording& recording,
                              const VulkanSplatDeviceFrame& frame,
                              const domain::splat::RenderSettings& settings,
                              const BackwardShape& shape, const BackwardBuffers& buffers,
                              const VulkanResidentGaussians& resident);
  static vulkan::VulkanComputeKernelDescription ChunkKernelDescription(bool collects_removal_cost);
  static domain::frame::CameraPoseVector SumCameraPoseGroups(vulkan::VulkanBuffer& pose_sums,
                                                             std::size_t group_count);

  vulkan::VulkanDevice& device_;
  SplatRasterResourcesWithVulkan& resources_;
  vulkan::VulkanComputeKernel checkpoints_;
  vulkan::VulkanComputeKernel per_chunk_;
  vulkan::VulkanComputeKernel per_chunk_with_removal_costs_;
  vulkan::VulkanComputeKernel chunk_counts_;
  vulkan::VulkanComputeKernel accumulate_;
  vulkan::VulkanComputeKernel scatter_slots_;
  vulkan::VulkanComputeKernel parameter_gradients_;
  vulkan::VulkanComputeKernel densify_gradients_;
  vulkan::VulkanComputeKernel removal_costs_;
  vulkan::VulkanBuffer* recorded_pose_sums_ = nullptr;
  std::size_t recorded_pose_groups_ = 0;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_BACKWARD_PASS_WITH_VULKAN_H_
