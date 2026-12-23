#ifndef INFRASTRUCTURE_SPLAT_TRAINING_PHOTOMETRIC_LOSS_CALCULATOR_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_PHOTOMETRIC_LOSS_CALCULATOR_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

#include "core/ports/reconstruction/photometric_loss_calculator.h"
#include "domain/frame/loss_weight_plane.h"
#include "domain/frame/rgb_image.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {
class PhotometricLossCalculatorWithVulkan final : public core::ports::PhotometricLossCalculator {
 public:
  explicit PhotometricLossCalculatorWithVulkan(std::shared_ptr<vulkan::VulkanDevice> device);
  ~PhotometricLossCalculatorWithVulkan() override;
  PhotometricLossCalculatorWithVulkan(const PhotometricLossCalculatorWithVulkan&) = delete;
  PhotometricLossCalculatorWithVulkan& operator=(const PhotometricLossCalculatorWithVulkan&) =
      delete;

  std::string backend_name() const override;

  domain::frame::PhotometricLoss Run(const domain::frame::RenderedImage& rendered,
                                     const domain::frame::RenderedImage& target) override;

  void RecordOnDevice(vulkan::VulkanComputeRecording& recording,
                      const vulkan::VulkanBuffer& rendered_planes,
                      const domain::frame::RgbImage& codes,
                      const domain::frame::LossWeightPlane& loss_weight, int rows, int cols,
                      const vulkan::VulkanBuffer& image_gradient);
  domain::frame::PhotometricLoss ReadRecordedLoss();

  const vulkan::VulkanBuffer* last_planes() const;
  static constexpr std::uint32_t kTargetPlane_ = 3;
  static constexpr float kDssimWeight_ = 0.4615f;
  static constexpr float kL2Weight_ = 4.615f;

 private:
  struct Resources;

  struct TargetInput {
    const domain::frame::RenderedImage* image = nullptr;
    const domain::frame::RgbImage* codes = nullptr;
    const domain::frame::LossWeightPlane* loss_weight = nullptr;
    int rows = 0;
    int cols = 0;
  };

  struct LossGrid {
    int rows = 0;
    int cols = 0;
    std::size_t plane_bytes = 0;
    double element_count = 0.0;
    std::uint32_t groups_x = 0;
    std::uint32_t groups_y = 0;
    std::size_t group_count = 0;
    std::uint32_t pixel_groups_x = 0;
    std::uint32_t pixel_groups_y = 0;
  };

  struct LossBuffers {
    vulkan::VulkanBuffer* images = nullptr;
    vulkan::VulkanBuffer* window_mass = nullptr;
    vulkan::VulkanBuffer* terms = nullptr;
    vulkan::VulkanBuffer* gradient = nullptr;
    vulkan::VulkanBuffer* group_sums = nullptr;
    vulkan::VulkanBuffer* codes = nullptr;
    vulkan::VulkanBuffer* weight_codes = nullptr;
    vulkan::VulkanBuffer* weights = nullptr;
  };

  struct GroupSums {
    double ssim = 0.0;
    double absolute = 0.0;
    double squared = 0.0;
  };

  struct RecordedLoss {
    LossGrid grid;
    vulkan::VulkanBuffer* group_sums = nullptr;
    vulkan::VulkanBuffer* gradient = nullptr;
  };

  static void ValidateDeviceInputs(const vulkan::VulkanBuffer& rendered_planes, int rows, int cols,
                                   const vulkan::VulkanBuffer& image_gradient);
  static void ValidateCodes(const domain::frame::RgbImage& codes,
                            const domain::frame::LossWeightPlane& loss_weight, int rows, int cols);
  void Record(vulkan::VulkanComputeRecording& recording,
              const domain::frame::RenderedImage* rendered,
              const vulkan::VulkanBuffer* rendered_planes, const TargetInput& target,
              const vulkan::VulkanBuffer* image_gradient);
  domain::frame::PhotometricLoss ReadLoss(bool reads_gradient);
  static LossGrid CalculateGrid(int rows, int cols);
  void UpdateWindow(const LossGrid& grid);
  void UpdateConstants(const LossGrid& grid);
  LossBuffers AcquireBuffers(const LossGrid& grid, const TargetInput& target);
  void RecordInputs(vulkan::VulkanComputeRecording& recording,
                    const domain::frame::RenderedImage* rendered,
                    const vulkan::VulkanBuffer* rendered_planes, const TargetInput& target,
                    const LossGrid& grid, const LossBuffers& buffers);
  void RecordTargetFromCodes(vulkan::VulkanComputeRecording& recording,
                             const domain::frame::RgbImage& codes, const LossGrid& grid,
                             const LossBuffers& buffers);
  void RecordWeightFromCodes(vulkan::VulkanComputeRecording& recording,
                             const domain::frame::LossWeightPlane& loss_weight,
                             const LossGrid& grid, const LossBuffers& buffers);
  static std::size_t WordAlignedBytes(std::size_t bytes);
  static void UploadColorPlanes(vulkan::VulkanComputeRecording& recording,
                                const domain::frame::RenderedImage& image, std::size_t first_plane,
                                const LossGrid& grid, vulkan::VulkanBuffer& destination);
  void RecordLossPasses(vulkan::VulkanComputeRecording& recording, const LossGrid& grid,
                        const LossBuffers& buffers, const vulkan::VulkanBuffer& gradient_target);
  void RecordWeightedGradient(vulkan::VulkanComputeRecording& recording, const LossGrid& grid,
                              const LossBuffers& buffers,
                              const vulkan::VulkanBuffer& gradient_target);
  static void RecordOutputs(vulkan::VulkanComputeRecording& recording, const LossGrid& grid,
                            const LossBuffers& buffers, const vulkan::VulkanBuffer* image_gradient);
  static domain::frame::RenderedImage ReadGradient(vulkan::VulkanBuffer& gradient,
                                                   const LossGrid& grid);
  static GroupSums ReadGroupSums(vulkan::VulkanBuffer& group_sums, const LossGrid& grid);
  static void AssignLossValues(const GroupSums& sums, const LossGrid& grid,
                               domain::frame::PhotometricLoss* loss);

  static void ValidateImages(const domain::frame::RenderedImage& rendered,
                             const domain::frame::RenderedImage& target);

  static constexpr std::size_t kColorChannels_ = 3;
  static constexpr std::size_t kTermPlanes_ = 9;
  static constexpr std::size_t kGroupSumTerms_ = 3;
  static constexpr double kSsimLuminanceStability_ = 0.01 * 0.01;
  static constexpr double kSsimContrastStability_ = 0.03 * 0.03;

  std::shared_ptr<vulkan::VulkanDevice> device_;
  std::unique_ptr<Resources> resources_;
  const vulkan::VulkanBuffer* last_planes_ = nullptr;
  RecordedLoss recorded_;
  std::mutex mutex_;
  static constexpr std::size_t kGradientPlaneCount_ = 4;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_PHOTOMETRIC_LOSS_CALCULATOR_WITH_VULKAN_H_
