#ifndef FEATURE_EXTRACTION_SCALE_SPACE_LAYOUT_GLSL_
#define FEATURE_EXTRACTION_SCALE_SPACE_LAYOUT_GLSL_

#include "common/image_feature_contract.h"

const int kFirstScale = PHASE_SFM_FIRST_SCALE;
const int kLastScale = PHASE_SFM_FIRST_SCALE + int(PHASE_SFM_LEVEL_COUNT) - 1;
const uint kBlurWeightRowSize = PHASE_SFM_BLUR_WEIGHT_ROW_SIZE;
const uint kDescriptorWordCount = PHASE_SFM_DESCRIPTOR_WORD_COUNT;
const uint kFeaturesPerKeypoint = PHASE_SFM_FEATURES_PER_KEYPOINT;
const uint kSpatialBinCount = PHASE_SFM_SPATIAL_BIN_COUNT;
const uint kAngularBinCount = PHASE_SFM_ANGULAR_BIN_COUNT;
const uint kDescriptorCellCount = kSpatialBinCount * kSpatialBinCount;
const uint kDescriptorSize = kDescriptorCellCount * kAngularBinCount;
const float kNoOrientation = -1.0;
const float kFloatEpsilon = 1.1920929e-7;

struct GpuScaleSpaceCandidate {
  float octave;
  float scale;
  float column;
  float row;
  float x;
  float y;
  float refined_scale;
  float response;
};

struct GpuKeypoint {
  float x;
  float y;
  float sigma;
  float level;
};

struct GpuFeature {
  uint is_valid;
  float orientation;
  uint descriptor_words[PHASE_SFM_DESCRIPTOR_WORD_COUNT];
};

layout(push_constant, std430) uniform ScaleSpaceConstants {
  uint width;
  uint height;
  uint source_width;
  uint source_height;
  uint source_level;
  uint destination_level;
  uint weight_row;
  uint radius;
  uint item_offset;
  uint item_count;
  int octave;
  float peak_threshold;
  float edge_threshold;
}
constants;

#endif
