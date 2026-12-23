#ifndef INFRASTRUCTURE_SFM_VULKAN_SPARSE_LEAST_SQUARES_GPU_TYPES_H_
#define INFRASTRUCTURE_SFM_VULKAN_SPARSE_LEAST_SQUARES_GPU_TYPES_H_

#include <cstddef>
#include <cstdint>

#include "infrastructure/sfm/shaders/common/sparse_least_squares_contract.h"

namespace phase::infrastructure::sfm {

struct GpuPointBlock {
  float inverse[9] = {};
  float gradient[3] = {};
  float extra[3] = {};
  float eliminated[3] = {};
};
static_assert(sizeof(GpuPointBlock) == 18 * 4,
              "GpuPointBlock must match sfm/common/least_squares_layout.glsl.");
static_assert(offsetof(GpuPointBlock, gradient) == 9 * 4 &&
                  offsetof(GpuPointBlock, eliminated) == 15 * 4,
              "GpuPointBlock must match sfm/common/least_squares_layout.glsl.");

struct GpuPointProduct {
  float product[3] = {};
  float predicted_decrease = 0.0f;
};
static_assert(sizeof(GpuPointProduct) == 4 * 4,
              "GpuPointProduct must match sfm/common/least_squares_layout.glsl.");

struct GpuCameraChunk {
  std::uint32_t first_slot = 0;
  std::uint32_t camera = 0;
};
static_assert(sizeof(GpuCameraChunk) == 2 * 4,
              "GpuCameraChunk must match sfm/common/least_squares_layout.glsl.");

struct GpuBundleAdjustmentCamera {
  float rotation[9] = {};
  float translation[3] = {};
};
static_assert(sizeof(GpuBundleAdjustmentCamera) == 12 * 4,
              "GpuBundleAdjustmentCamera must match bundle_adjustment_layout.glsl.");

struct GpuBundleAdjustmentIntrinsics {
  float focal_x = 0.0f;
  float focal_y = 0.0f;
  float center_x = 0.0f;
  float center_y = 0.0f;
  float radial = 0.0f;
  float model = 0.0f;
  float second_radial = 0.0f;
  float first_tangential = 0.0f;
  float second_tangential = 0.0f;
  float reserved[3] = {};
};
static_assert(sizeof(GpuBundleAdjustmentIntrinsics) == 12 * 4,
              "GpuBundleAdjustmentIntrinsics must match bundle_adjustment_layout.glsl.");
static_assert(offsetof(GpuBundleAdjustmentIntrinsics, model) == 5 * 4 &&
                  offsetof(GpuBundleAdjustmentIntrinsics, second_tangential) == 8 * 4,
              "GpuBundleAdjustmentIntrinsics must match bundle_adjustment_layout.glsl.");

struct GpuGlobalPositioningObservation {
  float offset[3] = {};
  float error[3] = {};
  float scale = 0.0f;
  float weight = 0.0f;
};
static_assert(sizeof(GpuGlobalPositioningObservation) ==
                  PHASE_SFM_GLOBAL_POSITIONING_LINEARIZATION_SIZE * 4,
              "GpuGlobalPositioningObservation must match global_positioning_layout.glsl.");
static_assert(offsetof(GpuGlobalPositioningObservation, scale) == 6 * 4,
              "GpuGlobalPositioningObservation must match global_positioning_layout.glsl.");

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_SPARSE_LEAST_SQUARES_GPU_TYPES_H_
