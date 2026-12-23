#ifndef INFRASTRUCTURE_SPLAT_TRAINING_GAUSSIAN_PARAMETER_UPDATER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_GAUSSIAN_PARAMETER_UPDATER_WITH_VULKAN_H_

#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/splat/training/splat_densify_kernels.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {
class GaussianParameterUpdaterWithVulkan final : public core::ports::GaussianParameterUpdater {
 public:
  static constexpr std::size_t kDensifyCounterCount_ = 4;
  explicit GaussianParameterUpdaterWithVulkan(std::shared_ptr<vulkan::VulkanDevice> device);
  ~GaussianParameterUpdaterWithVulkan() override;
  GaussianParameterUpdaterWithVulkan(const GaussianParameterUpdaterWithVulkan&) = delete;
  GaussianParameterUpdaterWithVulkan& operator=(const GaussianParameterUpdaterWithVulkan&) = delete;

  std::string backend_name() const override;

  void Load(const domain::splat::GaussianSet& gaussians,
            const domain::splat::AdamOptimizerState& state) override;

  void Step(const domain::splat::GaussianSetGradients& gradients,
            const domain::splat::OptimizationLearningRates& learning_rates) override;

  void LimitShDegree(int sh_degree) override;

  void ReadParameters(domain::splat::GaussianSet* gaussians) override;

  void Read(domain::splat::GaussianSet* gaussians,
            domain::splat::AdamOptimizerState* state) override;

  core::ports::StructureDensifyOutcome DensifyWithStructure(
      const core::ports::StructureDensifyRequest& request) override;
  void ResetOpacity(float decay) override;
  core::ports::StructureDensifyOutcome PruneByRemovalCost(float keep_fraction) override;
  void UpdateSmoothingFilter(const std::vector<domain::frame::PinholeCamera>& cameras) override;

  const VulkanResidentGaussians* resident_gaussians() const;
  bool IsOn(const vulkan::VulkanDevice& device) const;
  bool Holds(const domain::splat::GaussianSet& gaussians) const;

 private:
  struct Resources;

  static std::vector<float> PackSmoothingCameras(
      const std::vector<domain::frame::PinholeCamera>& cameras);
  static bool AreGradientsResident(const domain::splat::GaussianSetGradients& gradients);
  void RequireLoaded(const char* operation) const;
  std::vector<float> ReadColumns(vulkan::VulkanBuffer& source, std::size_t column_count);
  std::size_t ColumnCount() const;
  static std::vector<std::uint32_t> PackMoments(const domain::splat::AdamOptimizerState& state,
                                                std::size_t rows, std::size_t columns);
  static std::vector<float> FlattenColumns(const domain::splat::GaussianParameterMoments& moments,
                                           std::size_t rows, std::size_t columns);
  static std::uint32_t RoundToBFloat16(float value);
  static std::vector<float> UnpackMoments(const std::vector<float>& words, bool is_first);
  std::size_t ActiveColumnCount() const;
  int ActiveShDegree() const;
  std::size_t CurrentSlot(std::size_t slot) const;
  std::size_t NextSlot(std::size_t slot) const;
  std::array<std::uint32_t, kDensifyCounterCount_> Decide(
      const VulkanDensifyDecideConstants& constants, vulkan::VulkanBuffer& parameters,
      vulkan::VulkanBuffer& densify, vulkan::VulkanBuffer& plans, vulkan::VulkanBuffer& row_counts,
      vulkan::VulkanBuffer& counters);
  void WriteDecidedRows(std::size_t next_rows, VulkanDensifyWriteConstants write);
  void StartMoments();

  std::shared_ptr<vulkan::VulkanDevice> device_;
  std::unique_ptr<Resources> resources_;
  Eigen::Index count_ = 0;
  Eigen::Index sh_column_count_ = 0;
  int sh_degree_ = 0;
  std::optional<int> limited_sh_degree_;
  bool is_loaded_ = false;
  bool is_started_ = false;
  mutable bool is_alternate_ = false;
  static constexpr int kCapacityAttempts_ = 4;
  static constexpr float kSmoothingVarianceScale_ = 0.2f;
  static constexpr float kSmoothingScreenMargin_ = 0.15f;
  std::int64_t step_count_ = 0;
  mutable std::mutex mutex_;
  static constexpr float kMinAcceptProbability_ = 1e-6f;
  static constexpr double kRetryAcceptScale_ = 0.98;
  static constexpr float kSplitShrink_ = 1.6f;
  static constexpr float kOpacityEpsilon_ = 1e-6f;
  static constexpr int kMaxSplitFactor_ = 4;
  static constexpr std::uint32_t kFloatExponentMask_ = 0x7f800000u;
  static constexpr std::uint32_t kBFloat16Shift_ = 16u;
  static constexpr std::uint32_t kBFloat16Halfway_ = 0x7fffu;
  static constexpr std::uint32_t kBFloat16HighMask_ = 0xffff0000u;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_GAUSSIAN_PARAMETER_UPDATER_WITH_VULKAN_H_
