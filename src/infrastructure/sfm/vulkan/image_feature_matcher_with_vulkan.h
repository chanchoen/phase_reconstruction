#ifndef INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_MATCHER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_MATCHER_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stop_token>
#include <vector>

#include "core/ports/reconstruction/image_feature_matcher.h"
#include "infrastructure/sfm/vulkan/image_feature_gpu_types.h"
#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"

namespace phase::infrastructure::sfm {

class ImageFeatureMatcherWithVulkan final : public core::ports::ImageFeatureMatcher {
 public:
  explicit ImageFeatureMatcherWithVulkan(std::shared_ptr<StructureFromMotionDevice> device);

  std::vector<domain::sfm::ViewGraphPair> Run(
      const std::vector<domain::sfm::ImageFeatures>& features,
      const std::vector<domain::sfm::ViewGraphPair>& pairs,
      std::shared_ptr<core::ports::ProgressReporter> progress_reporter,
      std::stop_token stop_token) override;

 private:
  struct Resources;

  struct Batch {
    std::size_t first_pair = 0;
    std::size_t end_pair = 0;
    std::vector<std::uint32_t> directed_pair_rows;
    std::vector<GpuQueryTile> query_tiles;
    std::vector<GpuReverseRows> reverse_rows;
    std::uint32_t row_count = 0;
    std::uint32_t reverse_row_count = 0;
    std::uint64_t partial_count = 0;
  };

  static void ValidatePairs(const std::vector<domain::sfm::ImageFeatures>& features,
                            const std::vector<domain::sfm::ViewGraphPair>& pairs);
  static std::vector<std::uint32_t> CalculateFeatureOffsets(
      const std::vector<domain::sfm::ImageFeatures>& features);
  static void UploadDescriptors(vulkan::VulkanDevice& device,
                                const std::vector<domain::sfm::ImageFeatures>& features,
                                const std::vector<std::uint32_t>& feature_offsets,
                                Resources* resources);
  static Batch CalculateBatch(const std::vector<std::uint32_t>& feature_offsets,
                              const std::vector<domain::sfm::ViewGraphPair>& pairs,
                              std::size_t first_pair);
  static std::uint64_t CalculateTileCount(std::uint64_t query_count);
  static void AppendPair(const std::vector<std::uint32_t>& feature_offsets, std::size_t query_image,
                         std::size_t target_image, Batch* batch);
  static std::vector<std::uint32_t> MatchBatch(vulkan::VulkanDevice& device, const Batch& batch,
                                               Resources* resources);
  static void CollectMatches(const Batch& batch, const std::vector<std::uint32_t>& rows,
                             std::vector<domain::sfm::ViewGraphPair>* pairs);

  static constexpr std::uint64_t kMaxComparisonsPerDispatch_ = 1'000'000'000;
  static constexpr std::uint32_t kMaxRowsPerDispatch_ = 2'000'000;
  static constexpr std::uint32_t kMaxTilesPerDispatch_ = 65'535;
  static constexpr std::uint64_t kMaxPartialBytesPerDispatch_ = std::uint64_t{128} << 20;
  static constexpr std::size_t kMaxUploadBytesPerSubmission_ = std::size_t{32} << 20;

  std::shared_ptr<StructureFromMotionDevice> device_;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_MATCHER_WITH_VULKAN_H_
