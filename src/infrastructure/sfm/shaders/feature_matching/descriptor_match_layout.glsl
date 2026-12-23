#ifndef INFRASTRUCTURE_SFM_SHADERS_FEATURE_MATCHING_DESCRIPTOR_MATCH_LAYOUT_GLSL_
#define INFRASTRUCTURE_SFM_SHADERS_FEATURE_MATCHING_DESCRIPTOR_MATCH_LAYOUT_GLSL_

#include "common/image_feature_contract.h"

struct GpuQueryTile {
  uint first_row;
  uint query_feature;
  uint query_count;
  uint first_query;
  uint target_feature;
  uint target_count;
  uint partial_offset;
};

struct GpuTargetPartial {
  float best;
  float second;
  uint best_query;
};

struct GpuReverseRows {
  uint first_reverse_row;
  uint first_row;
  uint partial_offset;
  uint tile_count;
  uint row_count;
};

layout(push_constant, std430) uniform DescriptorMatchingConstants {
  uint item_count;
  uint row_count;
  float max_distance;
  float max_distance_ratio;
}
constants;

const uint kNoMatch = PHASE_SFM_NO_MATCH;
const float kSquaredDescriptorNorm = 262144.0;

struct DescriptorCandidates {
  float best;
  float second;
  uint best_index;
};

DescriptorCandidates NoDescriptorCandidates() {
  return DescriptorCandidates(0.0, 0.0, kNoMatch);
}

DescriptorCandidates MergeDescriptorCandidates(DescriptorCandidates merged, float best,
                                               float second, uint best_index) {
  if (best > merged.best || (best == merged.best && best_index < merged.best_index)) {
    return DescriptorCandidates(best, max(max(merged.second, second), merged.best), best_index);
  }
  return DescriptorCandidates(merged.best, max(max(merged.second, second), best),
                              merged.best_index);
}

float CalculateDescriptorDistance(float code_sum) {
  return acos(min(code_sum / kSquaredDescriptorNorm, 1.0));
}

uint AcceptedMatch(DescriptorCandidates candidates) {
  if (candidates.best_index == kNoMatch) {
    return kNoMatch;
  }
  const float best_distance = CalculateDescriptorDistance(candidates.best);
  if (best_distance > constants.max_distance ||
      best_distance >= constants.max_distance_ratio * CalculateDescriptorDistance(candidates.second)) {
    return kNoMatch;
  }
  return candidates.best_index;
}

#endif  // INFRASTRUCTURE_SFM_SHADERS_FEATURE_MATCHING_DESCRIPTOR_MATCH_LAYOUT_GLSL_
