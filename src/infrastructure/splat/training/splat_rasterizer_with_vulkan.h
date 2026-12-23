#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTERIZER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTERIZER_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "core/ports/reconstruction/splat_rasterizer_backend.h"
#include "domain/frame/loss_weight_plane.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::vulkan {
class VulkanComputeRecording;

}  // namespace phase::infrastructure::vulkan

namespace phase::infrastructure::splat {
class GaussianParameterUpdaterWithVulkan;
class PhotometricLossCalculatorWithVulkan;
class SplatRasterPassesWithVulkan;
class SplatStructureScorerWithVulkan;
class VulkanResidentGaussians;

class VulkanSplatRasterizerOptions {
 public:
  static constexpr std::size_t kTileEntryBandBytesPerEntry_ = 2 * 4 + 2 * 4 + 36 + 128;
  std::size_t tile_entry_band_bytes() const;
  void set_tile_entry_band_bytes(std::size_t tile_entry_band_bytes);
  std::size_t contribution_weight_bytes() const;
  void set_contribution_weight_bytes(std::size_t contribution_weight_bytes);

 private:
  std::size_t tile_entry_band_bytes_ = SplatPreparationPassWithVulkan::kTileEntryBudgetBytes_;
  std::size_t contribution_weight_bytes_ = std::size_t{256} << 20;
};

class SplatRasterizerWithVulkan final : public core::ports::SplatRasterizerBackend {
 public:
  static std::shared_ptr<SplatRasterizerWithVulkan> Create(
      std::string* unavailable_reason = nullptr);

  explicit SplatRasterizerWithVulkan(std::shared_ptr<vulkan::VulkanDevice> device,
                                     VulkanSplatRasterizerOptions options = {});
  ~SplatRasterizerWithVulkan() override;

  std::string backend_name() const override;

  domain::splat::SplatRasterizerMemoryBudget memory_budget() const override;
  void ReleaseCachedMemory() override;

  std::unique_ptr<core::ports::PhotometricLossCalculator> CreatePhotometricLossCalculator()
      override;
  std::unique_ptr<core::ports::GaussianParameterUpdater> CreateGaussianParameterUpdater() override;
  bool BindResidentParameters(core::ports::GaussianParameterUpdater* updater) override;

  std::optional<core::ports::SplatRasterizerForwardResult> Forward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override;
  std::optional<core::ports::SplatRasterizerForwardResult> ForwardGiven(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override;

  std::optional<core::ports::SplatRasterizerForwardResult> ForwardOnDevice(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override;

  std::shared_ptr<domain::splat::SplatContributions> Contributions(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data) override;

  std::optional<core::ports::SplatRasterizerLossAndBackwardResult> LossAndBackward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const core::ports::SplatRasterizerCache> cache,
      const domain::frame::RgbImage& codes,
      const domain::frame::LossWeightPlane& loss_weight) override;

  core::ports::SplatRasterizerWorkload last_workload() const override;

  const std::string& device_name() const;
  const std::shared_ptr<vulkan::VulkanDevice>& device() const;

 private:
  class ForwardCache;

  struct LossTarget {
    const domain::frame::RgbImage* codes = nullptr;
    const domain::frame::LossWeightPlane* loss_weight = nullptr;
  };

  static std::shared_ptr<vulkan::VulkanDevice> CreateDevice(std::string* unavailable_reason);
  const VulkanResidentGaussians& ResidentOf(const domain::splat::GaussianSet& gaussians) const;
  void WaitForSubmissions() const;
  void PrepareInputs(const domain::splat::GaussianSet& gaussians,
                     const domain::frame::PinholeCamera& camera,
                     const domain::splat::RenderSettings& settings);
  SplatPreparationPassWithVulkan& Prepare(const domain::splat::GaussianSet& gaussians,
                                          const domain::frame::PinholeCamera& camera,
                                          const domain::splat::RenderSettings& settings);
  core::ports::SplatRasterizerLossAndBackwardResult RunLossAndBackward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings, const LossTarget& target);
  bool TryLossAndBackwardOnDevice(const domain::splat::GaussianSet& gaussians,
                                  const domain::frame::PinholeCamera& camera,
                                  const domain::splat::RenderSettings& settings,
                                  const LossTarget& target, const VulkanResidentGaussians& resident,
                                  core::ports::SplatRasterizerLossAndBackwardResult* result);
  void RecordDeviceLoss(vulkan::VulkanComputeRecording& recording,
                        const domain::splat::RenderSettings& settings, const LossTarget& target);
  core::ports::SplatRasterizerLossAndBackwardResult RunLossAndBackwardInBands(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings, const LossTarget& target,
      const VulkanResidentGaussians& resident);
  void ScoreStructure(const domain::frame::PinholeCamera& camera,
                      const domain::splat::RenderSettings& settings,
                      const VulkanResidentGaussians& resident);
  core::ports::SplatRasterizerForwardResult CompleteForward(
      const SplatPreparationPassWithVulkan& prepared, domain::frame::RenderedImage image);
  void RecordWorkload(const SplatPreparationPassWithVulkan& prepared);
  bool IsCurrentFrame(const std::shared_ptr<const core::ports::SplatRasterizerCache>& cache) const;
  PhotometricLossCalculatorWithVulkan& DeviceLoss();

  static constexpr const char* kPipelineCacheName_ = "rasterizer";

  std::shared_ptr<vulkan::VulkanDevice> device_;
  VulkanSplatRasterizerOptions options_;
  std::unique_ptr<SplatPreparationPassWithVulkan> preparation_;
  std::unique_ptr<SplatRasterPassesWithVulkan> raster_;
  std::unique_ptr<PhotometricLossCalculatorWithVulkan> device_loss_;
  std::unique_ptr<SplatStructureScorerWithVulkan> structure_scorer_;
  std::uint64_t preparation_generation_ = 0;
  core::ports::SplatRasterizerWorkload workload_;
  GaussianParameterUpdaterWithVulkan* resident_updater_ = nullptr;
  mutable std::mutex mutex_;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_RASTERIZER_WITH_VULKAN_H_
