#ifndef INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_GPU_TYPES_H_
#define INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_GPU_TYPES_H_

#include <cstddef>
#include <cstdint>

#include "infrastructure/sfm/shaders/common/image_feature_contract.h"

namespace phase::infrastructure::sfm {

struct GpuScaleSpaceCandidate {
  float octave = 0.0f;
  float scale = 0.0f;
  float column = 0.0f;
  float row = 0.0f;
  float x = 0.0f;
  float y = 0.0f;
  float refined_scale = 0.0f;
  float response = 0.0f;
};
static_assert(sizeof(GpuScaleSpaceCandidate) == 8 * 4,
              "GpuScaleSpaceCandidate must match feature_extraction/scale_space_layout.glsl.");
static_assert(offsetof(GpuScaleSpaceCandidate, x) == 4 * 4 &&
                  offsetof(GpuScaleSpaceCandidate, response) == 7 * 4,
              "GpuScaleSpaceCandidate must match feature_extraction/scale_space_layout.glsl.");

struct GpuKeypoint {
  float x = 0.0f;
  float y = 0.0f;
  float sigma = 0.0f;
  float level = 0.0f;
};
static_assert(sizeof(GpuKeypoint) == 4 * 4,
              "GpuKeypoint must match feature_extraction/scale_space_layout.glsl.");

struct GpuFeature {
  std::uint32_t is_valid = 0;
  float orientation = 0.0f;
  std::uint32_t descriptor_words[PHASE_SFM_DESCRIPTOR_WORD_COUNT] = {};
};
static_assert(sizeof(GpuFeature) == (2 + PHASE_SFM_DESCRIPTOR_WORD_COUNT) * 4,
              "GpuFeature must match feature_extraction/scale_space_layout.glsl.");
static_assert(offsetof(GpuFeature, descriptor_words) == 2 * 4,
              "GpuFeature must match feature_extraction/scale_space_layout.glsl.");

struct GpuQueryTile {
  std::uint32_t first_row = 0;
  std::uint32_t query_feature = 0;
  std::uint32_t query_count = 0;
  std::uint32_t first_query = 0;
  std::uint32_t target_feature = 0;
  std::uint32_t target_count = 0;
  std::uint32_t partial_offset = 0;
};
static_assert(sizeof(GpuQueryTile) == 7 * 4,
              "GpuQueryTile must match feature_matching/descriptor_match_layout.glsl.");

struct GpuTargetPartial {
  float best = 0.0f;
  float second = 0.0f;
  std::uint32_t best_query = 0;
};
static_assert(sizeof(GpuTargetPartial) == 3 * 4,
              "GpuTargetPartial must match feature_matching/descriptor_match_layout.glsl.");

struct GpuReverseRows {
  std::uint32_t first_reverse_row = 0;
  std::uint32_t first_row = 0;
  std::uint32_t partial_offset = 0;
  std::uint32_t tile_count = 0;
  std::uint32_t row_count = 0;
};
static_assert(sizeof(GpuReverseRows) == 5 * 4,
              "GpuReverseRows must match feature_matching/descriptor_match_layout.glsl.");

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_IMAGE_FEATURE_GPU_TYPES_H_
