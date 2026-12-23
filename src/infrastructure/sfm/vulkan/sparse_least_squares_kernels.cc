#include "infrastructure/sfm/vulkan/sparse_least_squares_kernels.h"

namespace phase::infrastructure::sfm {

const vulkan::VulkanSpirv& VulkanLeastSquaresKernelSet::linearize() const {
  return linearize_;
}

void VulkanLeastSquaresKernelSet::set_linearize(const vulkan::VulkanSpirv& linearize) {
  linearize_ = linearize;
}

const vulkan::VulkanSpirv& VulkanLeastSquaresKernelSet::camera_order() const {
  return camera_order_;
}

void VulkanLeastSquaresKernelSet::set_camera_order(const vulkan::VulkanSpirv& camera_order) {
  camera_order_ = camera_order;
}

const vulkan::VulkanSpirv& VulkanLeastSquaresKernelSet::point_blocks() const {
  return point_blocks_;
}

void VulkanLeastSquaresKernelSet::set_point_blocks(const vulkan::VulkanSpirv& point_blocks) {
  point_blocks_ = point_blocks;
}

const vulkan::VulkanSpirv& VulkanLeastSquaresKernelSet::camera_blocks() const {
  return camera_blocks_;
}

void VulkanLeastSquaresKernelSet::set_camera_blocks(const vulkan::VulkanSpirv& camera_blocks) {
  camera_blocks_ = camera_blocks;
}

const vulkan::VulkanSpirv& VulkanLeastSquaresKernelSet::schur_points() const {
  return schur_points_;
}

void VulkanLeastSquaresKernelSet::set_schur_points(const vulkan::VulkanSpirv& schur_points) {
  schur_points_ = schur_points;
}

const vulkan::VulkanSpirv& VulkanLeastSquaresKernelSet::schur_camera_chunks() const {
  return schur_camera_chunks_;
}

void VulkanLeastSquaresKernelSet::set_schur_camera_chunks(
    const vulkan::VulkanSpirv& schur_camera_chunks) {
  schur_camera_chunks_ = schur_camera_chunks;
}

const vulkan::VulkanSpirv& VulkanLeastSquaresKernelSet::schur_camera_sums() const {
  return schur_camera_sums_;
}

void VulkanLeastSquaresKernelSet::set_schur_camera_sums(
    const vulkan::VulkanSpirv& schur_camera_sums) {
  schur_camera_sums_ = schur_camera_sums;
}

const vulkan::VulkanSpirv& VulkanLeastSquaresKernelSet::back_substitution() const {
  return back_substitution_;
}

void VulkanLeastSquaresKernelSet::set_back_substitution(
    const vulkan::VulkanSpirv& back_substitution) {
  back_substitution_ = back_substitution;
}

std::uint32_t VulkanLeastSquaresKernelSet::camera_size() const {
  return camera_size_;
}

void VulkanLeastSquaresKernelSet::set_camera_size(std::uint32_t camera_size) {
  camera_size_ = camera_size;
}

std::uint32_t VulkanLeastSquaresKernelSet::shared_size() const {
  return shared_size_;
}

void VulkanLeastSquaresKernelSet::set_shared_size(std::uint32_t shared_size) {
  shared_size_ = shared_size;
}

std::uint32_t VulkanLeastSquaresKernelSet::linearization_size() const {
  return linearization_size_;
}

void VulkanLeastSquaresKernelSet::set_linearization_size(std::uint32_t linearization_size) {
  linearization_size_ = linearization_size;
}

VulkanLeastSquaresKernelSet SparseLeastSquaresKernels::BundleAdjustment() {
  VulkanLeastSquaresKernelSet kernels;
  kernels.set_linearize(Spirv(kLinearizeBundleAdjustment_));
  kernels.set_camera_order(Spirv(kBundleAdjustmentCameraOrder_));
  kernels.set_point_blocks(Spirv(kBundleAdjustmentPointBlocks_));
  kernels.set_camera_blocks(Spirv(kBundleAdjustmentCameraBlocks_));
  kernels.set_schur_points(Spirv(kBundleAdjustmentSchurPoints_));
  kernels.set_schur_camera_chunks(Spirv(kBundleAdjustmentSchurCameraChunks_));
  kernels.set_schur_camera_sums(Spirv(kBundleAdjustmentSchurCameraSums_));
  kernels.set_back_substitution(Spirv(kBundleAdjustmentBackSubstitution_));
  kernels.set_camera_size(kBundleAdjustmentCameraSize_);
  kernels.set_shared_size(kBundleAdjustmentSharedSize_);
  kernels.set_linearization_size(kBundleAdjustmentLinearizationSize_);
  return kernels;
}

VulkanLeastSquaresKernelSet SparseLeastSquaresKernels::BundleAdjustmentWithTangentialDistortion() {
  VulkanLeastSquaresKernelSet kernels;
  kernels.set_linearize(Spirv(kLinearizeTangentialBundleAdjustment_));
  kernels.set_camera_order(Spirv(kTangentialBundleAdjustmentCameraOrder_));
  kernels.set_point_blocks(Spirv(kTangentialBundleAdjustmentPointBlocks_));
  kernels.set_camera_blocks(Spirv(kTangentialBundleAdjustmentCameraBlocks_));
  kernels.set_schur_points(Spirv(kTangentialBundleAdjustmentSchurPoints_));
  kernels.set_schur_camera_chunks(Spirv(kTangentialBundleAdjustmentSchurCameraChunks_));
  kernels.set_schur_camera_sums(Spirv(kTangentialBundleAdjustmentSchurCameraSums_));
  kernels.set_back_substitution(Spirv(kTangentialBundleAdjustmentBackSubstitution_));
  kernels.set_camera_size(kBundleAdjustmentCameraSize_);
  kernels.set_shared_size(kTangentialBundleAdjustmentSharedSize_);
  kernels.set_linearization_size(kTangentialBundleAdjustmentLinearizationSize_);
  return kernels;
}

VulkanLeastSquaresKernelSet SparseLeastSquaresKernels::GlobalPositioning() {
  VulkanLeastSquaresKernelSet kernels;
  kernels.set_linearize(Spirv(kLinearizeGlobalPositioning_));
  kernels.set_camera_order(Spirv(kGlobalPositioningCameraOrder_));
  kernels.set_point_blocks(Spirv(kGlobalPositioningPointBlocks_));
  kernels.set_camera_blocks(Spirv(kGlobalPositioningCameraBlocks_));
  kernels.set_schur_points(Spirv(kGlobalPositioningSchurPoints_));
  kernels.set_schur_camera_chunks(Spirv(kGlobalPositioningSchurCameraChunks_));
  kernels.set_schur_camera_sums(Spirv(kGlobalPositioningSchurCameraSums_));
  kernels.set_back_substitution(Spirv(kGlobalPositioningBackSubstitution_));
  kernels.set_camera_size(kGlobalPositioningCameraSize_);
  kernels.set_shared_size(kGlobalPositioningSharedSize_);
  kernels.set_linearization_size(kGlobalPositioningLinearizationSize_);
  return kernels;
}

}  // namespace phase::infrastructure::sfm
