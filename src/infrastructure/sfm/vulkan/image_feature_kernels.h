#ifndef INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_KERNELS_H_
#define INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_KERNELS_H_

#include <cstddef>
#include <cstdint>

#include "domain/sfm/image_features.h"
#include "infrastructure/sfm/shaders/common/image_feature_contract.h"
#include "infrastructure/vulkan/pipeline/spirv_workgroup_size_calculator.h"
#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

namespace phase::infrastructure::sfm {

struct VulkanScaleSpaceConstants {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::uint32_t source_width = 0;
  std::uint32_t source_height = 0;
  std::uint32_t source_level = 0;
  std::uint32_t destination_level = 0;
  std::uint32_t weight_row = 0;
  std::uint32_t radius = 0;
  std::uint32_t item_offset = 0;
  std::uint32_t item_count = 0;
  std::int32_t octave = 0;
  float peak_threshold = 0.0f;
  float edge_threshold = 0.0f;
};
static_assert(sizeof(VulkanScaleSpaceConstants) == 52,
              "VulkanScaleSpaceConstants must match feature_extraction/scale_space_layout.glsl.");

struct VulkanDescriptorMatchingConstants {
  std::uint32_t item_count = 0;
  std::uint32_t row_count = 0;
  float max_distance = 0.0f;
  float max_distance_ratio = 0.0f;
};
static_assert(sizeof(VulkanDescriptorMatchingConstants) == 16,
              "VulkanDescriptorMatchingConstants must match "
              "feature_matching/descriptor_match_layout.glsl.");

class ImageFeatureKernels {
 public:
  static constexpr std::uint32_t kImageWorkgroupSize_ = 8;
  static constexpr std::uint32_t kKeypointWorkgroupSize_ = 64;
  static constexpr std::uint32_t kMatchQueryTileSize_ = PHASE_SFM_MATCH_QUERY_TILE_SIZE;
  static constexpr std::uint32_t kFeaturesPerKeypoint_ = PHASE_SFM_FEATURES_PER_KEYPOINT;
  static constexpr std::uint32_t kDescriptorCellCount_ =
      PHASE_SFM_SPATIAL_BIN_COUNT * PHASE_SFM_SPATIAL_BIN_COUNT;

  static vulkan::VulkanSpirv UpsampleGrayImage() { return Spirv(kUpsampleGrayImage_); }
  static vulkan::VulkanSpirv BlurRows() { return Spirv(kBlurRows_); }
  static vulkan::VulkanSpirv BlurColumns() { return Spirv(kBlurColumns_); }
  static vulkan::VulkanSpirv DownsampleLevel() { return Spirv(kDownsampleLevel_); }
  static vulkan::VulkanSpirv DetectExtrema() { return Spirv(kDetectExtrema_); }
  static vulkan::VulkanSpirv OrientKeypoints() { return Spirv(kOrientKeypoints_); }
  static vulkan::VulkanSpirv AccumulateDescriptorCells() {
    return Spirv(kAccumulateDescriptorCells_);
  }
  static vulkan::VulkanSpirv EncodeDescriptors() { return Spirv(kEncodeDescriptors_); }
  static vulkan::VulkanSpirv MatchDescriptors() { return Spirv(kMatchDescriptors_); }
  static vulkan::VulkanSpirv MatchReverseDescriptors() { return Spirv(kMatchReverseDescriptors_); }

 private:
  template <std::size_t kCount>
  static vulkan::VulkanSpirv Spirv(const std::uint32_t (&words)[kCount]) {
    return {words, kCount};
  }

  static constexpr std::uint32_t kUpsampleGrayImage_[] = {
#include "infrastructure/sfm/shaders/feature_extraction/upsample_gray_image_comp_spirv.inc"
  };
  static constexpr std::uint32_t kBlurRows_[] = {
#include "infrastructure/sfm/shaders/feature_extraction/blur_scale_space_rows_comp_spirv.inc"
  };
  static constexpr std::uint32_t kBlurColumns_[] = {
#include "infrastructure/sfm/shaders/feature_extraction/blur_scale_space_columns_comp_spirv.inc"
  };
  static constexpr std::uint32_t kDownsampleLevel_[] = {
#include "infrastructure/sfm/shaders/feature_extraction/downsample_scale_space_level_comp_spirv.inc"
  };
  static constexpr std::uint32_t kDetectExtrema_[] = {
#include "infrastructure/sfm/shaders/feature_extraction/detect_scale_space_extrema_comp_spirv.inc"
  };
  static constexpr std::uint32_t kOrientKeypoints_[] = {
#include "infrastructure/sfm/shaders/feature_extraction/orient_scale_space_keypoints_comp_spirv.inc"
  };
  static constexpr std::uint32_t kAccumulateDescriptorCells_[] = {
#include "infrastructure/sfm/shaders/feature_extraction/accumulate_descriptor_cells_comp_spirv.inc"
  };
  static constexpr std::uint32_t kEncodeDescriptors_[] = {
#include "infrastructure/sfm/shaders/feature_extraction/encode_descriptors_comp_spirv.inc"
  };
  static constexpr std::uint32_t kMatchDescriptors_[] = {
#include "infrastructure/sfm/shaders/feature_matching/match_descriptors_comp_spirv.inc"
  };
  static constexpr std::uint32_t kMatchReverseDescriptors_[] = {
#include "infrastructure/sfm/shaders/feature_matching/match_reverse_descriptors_comp_spirv.inc"
  };
  static_assert(
      vulkan::SpirvWorkgroupSizeCalculator::Run(kMatchDescriptors_).Equals(kMatchQueryTileSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kMatchReverseDescriptors_)
                    .Equals(kKeypointWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kUpsampleGrayImage_)
                    .Equals(kImageWorkgroupSize_, kImageWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kBlurRows_)
                    .Equals(kImageWorkgroupSize_, kImageWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kBlurColumns_)
                    .Equals(kImageWorkgroupSize_, kImageWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kDownsampleLevel_)
                    .Equals(kImageWorkgroupSize_, kImageWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kDetectExtrema_)
                    .Equals(kImageWorkgroupSize_, kImageWorkgroupSize_));
  static_assert(
      vulkan::SpirvWorkgroupSizeCalculator::Run(kOrientKeypoints_).Equals(kKeypointWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kAccumulateDescriptorCells_)
                    .Equals(kKeypointWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kEncodeDescriptors_)
                    .Equals(kKeypointWorkgroupSize_));
  static_assert(static_cast<Eigen::Index>(kDescriptorCellCount_ * PHASE_SFM_ANGULAR_BIN_COUNT) ==
                domain::sfm::ImageFeatures::kDescriptorSize_);
  static_assert(static_cast<Eigen::Index>(PHASE_SFM_DESCRIPTOR_WORD_COUNT *
                                          sizeof(std::uint32_t)) ==
                domain::sfm::ImageFeatures::kDescriptorSize_);
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_KERNELS_H_
