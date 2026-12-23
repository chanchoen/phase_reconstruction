#ifndef INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_EXTRACTOR_WITH_VULKAN_H_
#define INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_EXTRACTOR_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stop_token>
#include <vector>

#include "core/ports/reconstruction/image_feature_extractor.h"
#include "infrastructure/sfm/vulkan/image_feature_gpu_types.h"
#include "infrastructure/sfm/vulkan/scale_space_layout_calculator.h"
#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"

namespace phase::infrastructure::sfm {

struct VulkanScaleSpaceConstants;

class ImageFeatureExtractorWithVulkan final : public core::ports::ImageFeatureExtractor {
 public:
  explicit ImageFeatureExtractorWithVulkan(std::shared_ptr<StructureFromMotionDevice> device);

  std::vector<domain::sfm::ImageFeatures> Run(const std::vector<domain::frame::RgbImage>& images,
                                              std::size_t max_keypoint_count,
                                              std::stop_token stop_token) override;

 private:
  struct Resources;

  struct Keypoint {
    std::size_t octave_index = 0;
    float scale_index = 0.0f;
    float column = 0.0f;
    float row = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
    float scale = 0.0f;
    float response = 0.0f;
  };

  static domain::sfm::ImageFeatures ExtractImage(vulkan::VulkanDevice& device,
                                                 const domain::frame::RgbImage& image,
                                                 std::size_t max_keypoint_count,
                                                 Resources* resources);
  static void AcquireBuffers(const ScaleSpaceLayout& layout, std::size_t image_pixel_count,
                             std::size_t max_keypoint_count, Resources* resources);
  static void DetectCandidates(vulkan::VulkanDevice& device, const domain::frame::RgbImage& image,
                               const ScaleSpaceLayout& layout, Resources* resources);
  static std::vector<float> CalculateGrayImage(const domain::frame::RgbImage& image);
  static void RecordFirstLevel(const ScaleSpaceLayout& layout, std::size_t octave_index,
                               const domain::frame::RgbImage& image,
                               vulkan::VulkanComputeRecording* recording, Resources* resources);
  static void RecordBlur(const ScaleSpaceLayout& layout, std::size_t octave_index,
                         std::uint32_t source_level, std::uint32_t destination_level,
                         std::uint32_t blur_row, vulkan::VulkanComputeRecording* recording,
                         Resources* resources);
  static void RecordDetection(const ScaleSpaceOctave& octave, std::size_t octave_index,
                              vulkan::VulkanComputeRecording* recording, Resources* resources);
  static std::vector<Keypoint> ReadCandidates(const ScaleSpaceLayout& layout,
                                              const Resources& resources);
  static std::vector<Keypoint> SelectKeypoints(std::vector<Keypoint> candidates,
                                               std::size_t max_keypoint_count);
  static bool IsCoarserOrStronger(const Keypoint& first, const Keypoint& second);
  static bool IsBefore(const Keypoint& first, const Keypoint& second);
  static void DescribeKeypoints(vulkan::VulkanDevice& device, const ScaleSpaceLayout& layout,
                                const std::vector<Keypoint>& keypoints, Resources* resources);
  static std::vector<GpuKeypoint> CalculateKeypointRecords(const std::vector<Keypoint>& keypoints);
  static void RecordOctaveDescription(const ScaleSpaceOctave& octave, std::size_t octave_index,
                                      std::size_t first, std::size_t end,
                                      vulkan::VulkanComputeRecording* recording,
                                      Resources* resources);
  static void RecordEncoding(std::size_t keypoint_count, vulkan::VulkanComputeRecording* recording,
                             Resources* resources);
  static domain::sfm::ImageFeatures ReadFeatures(const ScaleSpaceLayout& layout,
                                                 const std::vector<Keypoint>& keypoints,
                                                 const Resources& resources);
  static VulkanScaleSpaceConstants CalculateOctaveConstants(const ScaleSpaceOctave& octave);

  static constexpr std::size_t kMaxCandidateCount_ = 131072;
  static constexpr std::size_t kCandidateCountWords_ = 4;
  static constexpr float kPeakThreshold_ = 0.02f / ScaleSpaceLayoutCalculator::kOctaveResolution_;
  static constexpr float kEdgeThreshold_ = 10.0f;

  std::shared_ptr<StructureFromMotionDevice> device_;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_EXTRACTOR_WITH_VULKAN_H_
