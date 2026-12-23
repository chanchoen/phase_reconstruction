#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_STRUCTURE_SCORER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_STRUCTURE_SCORER_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/splat/training/splat_densify_kernels.h"
#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {
class SplatStructureScorerWithVulkan {
 public:
  explicit SplatStructureScorerWithVulkan(vulkan::VulkanDevice& device);
  ~SplatStructureScorerWithVulkan();
  SplatStructureScorerWithVulkan(const SplatStructureScorerWithVulkan&) = delete;
  SplatStructureScorerWithVulkan& operator=(const SplatStructureScorerWithVulkan&) = delete;

  void Run(const vulkan::VulkanBuffer& target_planes, std::uint32_t first_target_plane, int rows,
           int cols, const VulkanResidentGaussians& resident,
           const vulkan::VulkanBuffer& mean_pixels, const vulkan::VulkanBuffer& sorted_slots,
           const domain::frame::PinholeCamera& camera,
           const domain::splat::RenderSettings& settings);

 private:
  enum Plane : std::uint32_t {
    kImageA = 0,
    kImageB = 3,
    kScratch = 6,
    kBase = 9,
    kIntegrated = 12,
    kBand = 15,
    kAccumulator = 16,
    kField = 20,
    kPlaneCount = 23
  };

  static std::vector<vulkan::VulkanBufferPoolSlot> WorkSlots();
  void RecordStep(vulkan::VulkanComputeRecording& recording,
                  VulkanStructureFieldConstants constants);
  void RecordBlur(vulkan::VulkanComputeRecording& recording, std::uint32_t source,
                  std::uint32_t destination, std::uint32_t channels, float sigma);
  void RecordField(vulkan::VulkanComputeRecording& recording, std::uint32_t first_target_plane);
  void RecordScore(vulkan::VulkanComputeRecording& recording,
                   const VulkanResidentGaussians& resident, const vulkan::VulkanBuffer& mean_pixels,
                   const vulkan::VulkanBuffer& sorted_slots,
                   const domain::frame::PinholeCamera& camera,
                   const domain::splat::RenderSettings& settings);

  static constexpr std::uint32_t kCopyTargetMode_ = 0;
  static constexpr std::uint32_t kBlurRowsMode_ = 1;
  static constexpr std::uint32_t kBlurColumnsMode_ = 2;
  static constexpr std::uint32_t kSobelTensorMode_ = 3;
  static constexpr std::uint32_t kBandEnergyMode_ = 4;
  static constexpr std::uint32_t kAccumulateLevelMode_ = 5;
  static constexpr std::uint32_t kClearMode_ = 6;
  static constexpr std::uint32_t kFinalizeMode_ = 7;
  static constexpr int kLevelCount_ = 4;
  static constexpr float kBaseSigma_ = 1.5f;
  static constexpr float kIntegrationFactor_ = 3.0f;
  static constexpr float kBandSharpness_ = 3.0f;
  static constexpr float kMinEnergy_ = 1e-6f;
  static constexpr float kKernelTruncation_ = 4.0f;

  vulkan::VulkanDevice& device_;
  vulkan::VulkanComputeKernel field_;
  vulkan::VulkanComputeKernel score_;
  vulkan::VulkanBufferPool buffers_;
  vulkan::VulkanFrameRing frames_;
  vulkan::VulkanStagingRing uploads_;
  const vulkan::VulkanBuffer* target_planes_ = nullptr;
  vulkan::VulkanBuffer* work_ = nullptr;
  int rows_ = 0;
  int cols_ = 0;
  static constexpr float kMinVariance_ = 1e-6f;
  static constexpr std::uint32_t kAccumulatorChannelCount_ = 4;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_STRUCTURE_SCORER_WITH_VULKAN_H_
