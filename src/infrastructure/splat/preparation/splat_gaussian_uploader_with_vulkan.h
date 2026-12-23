#ifndef INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_GAUSSIAN_UPLOADER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_GAUSSIAN_UPLOADER_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat {
class SplatGaussianUploaderWithVulkan {
 public:
  explicit SplatGaussianUploaderWithVulkan(vulkan::VulkanDevice& device);
  SplatGaussianUploaderWithVulkan(const SplatGaussianUploaderWithVulkan&) = delete;
  SplatGaussianUploaderWithVulkan& operator=(const SplatGaussianUploaderWithVulkan&) = delete;

  void UploadParts(SplatPreparationResourcesWithVulkan& resources,
                   const std::vector<const domain::splat::GaussianSet*>& parts,
                   const std::vector<int>& first_indices);

  static void ValidateReservation(int row_count, int sh_degree);
  void ReserveRows(SplatPreparationResourcesWithVulkan& resources, int row_count, int sh_degree);

  void ValidatePages(const std::vector<std::pair<int, const domain::splat::GaussianSet*>>& pages,
                     int row_stride) const;
  void UploadPages(SplatPreparationResourcesWithVulkan& resources,
                   const std::vector<std::pair<int, const domain::splat::GaussianSet*>>& pages,
                   int row_stride);
  static std::vector<float> PageOpacities(const domain::splat::GaussianSet& page, int row_stride);

  static void ValidateResident(const VulkanResidentGaussians& resident);
  void UseResident(const VulkanResidentGaussians& resident);

  void ValidateFrame(const domain::frame::PinholeCamera& camera,
                     const domain::splat::RenderSettings& settings) const;
  void Release();

  int gaussian_count() const;
  int sh_degree() const;
  int sh_column_count() const;
  bool has_gaussians() const;
  const vulkan::VulkanBuffer* external_gaussians() const;
  const vulkan::VulkanBuffer* external_smoothing() const;
  std::size_t gaussian_bytes() const;

 private:
  struct PartRows {
    std::size_t count = 0;
    int sh_degree = 0;
  };

  static constexpr std::uint32_t kQuietNanBits_ = 0x7FC00000u;
  static constexpr int kMaxShDegree_ = 3;

  static PartRows CalculatePartRows(const std::vector<const domain::splat::GaussianSet*>& parts,
                                    const std::vector<int>& first_indices);
  static std::size_t CalculateShColumnCount(int sh_degree);
  static void ValidateColumnCapacity(std::size_t column_count, std::size_t count);
  static void UploadPart(vulkan::VulkanComputeRecording& recording,
                         vulkan::VulkanBuffer& destination, std::size_t count,
                         const domain::splat::GaussianSet& gaussians, std::size_t first_row);
  static void UploadPage(vulkan::VulkanComputeRecording& recording,
                         vulkan::VulkanBuffer& destination, std::size_t count,
                         const domain::splat::GaussianSet& gaussians, std::size_t first_row,
                         const std::vector<float>& opacities);
  static void UploadGeometryColumns(vulkan::VulkanComputeRecording& recording,
                                    vulkan::VulkanBuffer& destination, std::size_t count,
                                    const domain::splat::GaussianSet& gaussians,
                                    std::size_t first_row);
  static void UploadColumns(vulkan::VulkanComputeRecording& recording,
                            vulkan::VulkanBuffer& destination, std::size_t count,
                            const Eigen::Ref<const Eigen::MatrixXf>& source,
                            std::size_t first_column, std::size_t first_row);
  static std::size_t CalculateOpacityOffset(std::size_t count, std::size_t first_row);

  void Remember(int count, int sh_degree, int sh_column_count);

  vulkan::VulkanDevice& device_;
  const vulkan::VulkanBuffer* external_gaussians_ = nullptr;
  const vulkan::VulkanBuffer* external_smoothing_ = nullptr;
  int gaussian_count_ = 0;
  int sh_degree_ = 0;
  int sh_column_count_ = 0;
  bool has_gaussians_ = false;
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_PREPARATION_SPLAT_GAUSSIAN_UPLOADER_WITH_VULKAN_H_
