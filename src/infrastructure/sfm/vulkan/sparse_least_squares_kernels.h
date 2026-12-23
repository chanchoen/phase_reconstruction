#ifndef INFRASTRUCTURE_SFM_VULKAN_SPARSE_LEAST_SQUARES_KERNELS_H_
#define INFRASTRUCTURE_SFM_VULKAN_SPARSE_LEAST_SQUARES_KERNELS_H_

#include <cstddef>
#include <cstdint>

#include "infrastructure/sfm/shaders/common/sparse_least_squares_contract.h"
#include "infrastructure/vulkan/pipeline/spirv_workgroup_size_calculator.h"
#include "infrastructure/vulkan/pipeline/vulkan_shader_module.h"

namespace phase::infrastructure::sfm {

struct VulkanLeastSquaresConstants {
  std::uint32_t item_count = 0;
  std::uint32_t camera_count = 0;
  float damping = 0.0f;
  float huber_scale = 0.0f;
};
static_assert(sizeof(VulkanLeastSquaresConstants) == 16,
              "VulkanLeastSquaresConstants must match sfm/common/least_squares_layout.glsl.");

class VulkanLeastSquaresKernelSet {
 public:
  const vulkan::VulkanSpirv& linearize() const;
  void set_linearize(const vulkan::VulkanSpirv& linearize);
  const vulkan::VulkanSpirv& camera_order() const;
  void set_camera_order(const vulkan::VulkanSpirv& camera_order);
  const vulkan::VulkanSpirv& point_blocks() const;
  void set_point_blocks(const vulkan::VulkanSpirv& point_blocks);
  const vulkan::VulkanSpirv& camera_blocks() const;
  void set_camera_blocks(const vulkan::VulkanSpirv& camera_blocks);
  const vulkan::VulkanSpirv& schur_points() const;
  void set_schur_points(const vulkan::VulkanSpirv& schur_points);
  const vulkan::VulkanSpirv& schur_camera_chunks() const;
  void set_schur_camera_chunks(const vulkan::VulkanSpirv& schur_camera_chunks);
  const vulkan::VulkanSpirv& schur_camera_sums() const;
  void set_schur_camera_sums(const vulkan::VulkanSpirv& schur_camera_sums);
  const vulkan::VulkanSpirv& back_substitution() const;
  void set_back_substitution(const vulkan::VulkanSpirv& back_substitution);
  std::uint32_t camera_size() const;
  void set_camera_size(std::uint32_t camera_size);
  std::uint32_t shared_size() const;
  void set_shared_size(std::uint32_t shared_size);
  std::uint32_t linearization_size() const;
  void set_linearization_size(std::uint32_t linearization_size);

 private:
  vulkan::VulkanSpirv linearize_;
  vulkan::VulkanSpirv camera_order_;
  vulkan::VulkanSpirv point_blocks_;
  vulkan::VulkanSpirv camera_blocks_;
  vulkan::VulkanSpirv schur_points_;
  vulkan::VulkanSpirv schur_camera_chunks_;
  vulkan::VulkanSpirv schur_camera_sums_;
  vulkan::VulkanSpirv back_substitution_;
  std::uint32_t camera_size_ = 0;
  std::uint32_t shared_size_ = 0;
  std::uint32_t linearization_size_ = 0;
};

class SparseLeastSquaresKernels {
 public:
  static constexpr std::uint32_t kObservationWorkgroupSize_ = 256;
  static constexpr std::uint32_t kPointWorkgroupSize_ = 64;
  static constexpr std::uint32_t kCameraWorkgroupSize_ = 16;
  static constexpr std::uint32_t kCameraChunkWorkgroupSize_ = 64;
  static constexpr std::uint32_t kCameraChunkSize_ = 32;
  static constexpr std::uint32_t kBundleAdjustmentResidualSize_ =
      PHASE_SFM_BUNDLE_ADJUSTMENT_RESIDUAL_SIZE;
  static constexpr std::uint32_t kBundleAdjustmentCameraSize_ =
      PHASE_SFM_BUNDLE_ADJUSTMENT_CAMERA_SIZE;
  static constexpr std::uint32_t kBundleAdjustmentSharedSize_ =
      PHASE_SFM_BUNDLE_ADJUSTMENT_SHARED_SIZE;
  static constexpr std::uint32_t kBundleAdjustmentLinearizationSize_ =
      PHASE_SFM_BUNDLE_ADJUSTMENT_SHARED_JACOBIAN_OFFSET +
      kBundleAdjustmentResidualSize_ * kBundleAdjustmentSharedSize_;
  static constexpr std::uint32_t kTangentialBundleAdjustmentSharedSize_ =
      PHASE_SFM_TANGENTIAL_BUNDLE_ADJUSTMENT_SHARED_SIZE;
  static constexpr std::uint32_t kTangentialBundleAdjustmentLinearizationSize_ =
      PHASE_SFM_BUNDLE_ADJUSTMENT_SHARED_JACOBIAN_OFFSET +
      kBundleAdjustmentResidualSize_ * kTangentialBundleAdjustmentSharedSize_;
  static constexpr std::uint32_t kGlobalPositioningCameraSize_ =
      PHASE_SFM_GLOBAL_POSITIONING_CAMERA_SIZE;
  static constexpr std::uint32_t kGlobalPositioningSharedSize_ =
      PHASE_SFM_GLOBAL_POSITIONING_SHARED_SIZE;
  static constexpr std::uint32_t kGlobalPositioningLinearizationSize_ =
      PHASE_SFM_GLOBAL_POSITIONING_LINEARIZATION_SIZE;

  static VulkanLeastSquaresKernelSet BundleAdjustment();
  static VulkanLeastSquaresKernelSet BundleAdjustmentWithTangentialDistortion();
  static VulkanLeastSquaresKernelSet GlobalPositioning();

 private:
  template <std::size_t kCount>
  static vulkan::VulkanSpirv Spirv(const std::uint32_t (&words)[kCount]) {
    return {words, kCount};
  }

  static constexpr std::uint32_t kLinearizeBundleAdjustment_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/linearize_bundle_adjustment_comp_spirv.inc"
  };
  static constexpr std::uint32_t kBundleAdjustmentPointBlocks_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/calculate_bundle_adjustment_point_blocks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kBundleAdjustmentCameraBlocks_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/calculate_bundle_adjustment_camera_blocks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kBundleAdjustmentSchurPoints_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/apply_schur_bundle_adjustment_points_comp_spirv.inc"
  };
  static constexpr std::uint32_t kBundleAdjustmentSchurCameraChunks_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/apply_schur_bundle_adjustment_camera_chunks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kBundleAdjustmentSchurCameraSums_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/sum_bundle_adjustment_camera_chunks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kBundleAdjustmentCameraOrder_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/order_bundle_adjustment_linearization_by_camera_comp_spirv.inc"
  };
  static constexpr std::uint32_t kBundleAdjustmentBackSubstitution_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/back_substitute_bundle_adjustment_points_comp_spirv.inc"
  };
  static constexpr std::uint32_t kLinearizeTangentialBundleAdjustment_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/linearize_tangential_bundle_adjustment_comp_spirv.inc"
  };
  static constexpr std::uint32_t kTangentialBundleAdjustmentCameraOrder_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/order_tangential_bundle_adjustment_linearization_by_camera_comp_spirv.inc"
  };
  static constexpr std::uint32_t kTangentialBundleAdjustmentPointBlocks_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/calculate_tangential_bundle_adjustment_point_blocks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kTangentialBundleAdjustmentCameraBlocks_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/calculate_tangential_bundle_adjustment_camera_blocks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kTangentialBundleAdjustmentSchurPoints_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/apply_schur_tangential_bundle_adjustment_points_comp_spirv.inc"
  };
  static constexpr std::uint32_t kTangentialBundleAdjustmentSchurCameraChunks_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/apply_schur_tangential_bundle_adjustment_camera_chunks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kTangentialBundleAdjustmentSchurCameraSums_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/sum_tangential_bundle_adjustment_camera_chunks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kTangentialBundleAdjustmentBackSubstitution_[] = {
#include "infrastructure/sfm/shaders/bundle_adjustment/back_substitute_tangential_bundle_adjustment_points_comp_spirv.inc"
  };
  static constexpr std::uint32_t kLinearizeGlobalPositioning_[] = {
#include "infrastructure/sfm/shaders/global_positioning/linearize_global_positioning_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGlobalPositioningPointBlocks_[] = {
#include "infrastructure/sfm/shaders/global_positioning/calculate_global_positioning_point_blocks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGlobalPositioningCameraBlocks_[] = {
#include "infrastructure/sfm/shaders/global_positioning/calculate_global_positioning_camera_blocks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGlobalPositioningSchurPoints_[] = {
#include "infrastructure/sfm/shaders/global_positioning/apply_schur_global_positioning_points_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGlobalPositioningSchurCameraChunks_[] = {
#include "infrastructure/sfm/shaders/global_positioning/apply_schur_global_positioning_camera_chunks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGlobalPositioningSchurCameraSums_[] = {
#include "infrastructure/sfm/shaders/global_positioning/sum_global_positioning_camera_chunks_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGlobalPositioningCameraOrder_[] = {
#include "infrastructure/sfm/shaders/global_positioning/order_global_positioning_linearization_by_camera_comp_spirv.inc"
  };
  static constexpr std::uint32_t kGlobalPositioningBackSubstitution_[] = {
#include "infrastructure/sfm/shaders/global_positioning/back_substitute_global_positioning_points_comp_spirv.inc"
  };
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kLinearizeBundleAdjustment_)
                    .Equals(kObservationWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kLinearizeGlobalPositioning_)
                    .Equals(kObservationWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kBundleAdjustmentPointBlocks_)
                    .Equals(kPointWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kBundleAdjustmentCameraBlocks_)
                    .Equals(kCameraWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kGlobalPositioningSchurPoints_)
                    .Equals(kPointWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kGlobalPositioningSchurCameraChunks_)
                    .Equals(kCameraChunkWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kBundleAdjustmentSchurCameraChunks_)
                    .Equals(kCameraChunkWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kBundleAdjustmentSchurCameraSums_)
                    .Equals(kCameraWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kBundleAdjustmentCameraOrder_)
                    .Equals(kObservationWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kBundleAdjustmentBackSubstitution_)
                    .Equals(kPointWorkgroupSize_));
  static_assert(
      vulkan::SpirvWorkgroupSizeCalculator::Run(kTangentialBundleAdjustmentBackSubstitution_)
          .Equals(kPointWorkgroupSize_));
  static_assert(vulkan::SpirvWorkgroupSizeCalculator::Run(kGlobalPositioningBackSubstitution_)
                    .Equals(kPointWorkgroupSize_));
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_SPARSE_LEAST_SQUARES_KERNELS_H_
