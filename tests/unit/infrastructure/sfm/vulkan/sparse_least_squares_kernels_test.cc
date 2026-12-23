#include "infrastructure/sfm/vulkan/sparse_least_squares_kernels.h"

#include <gtest/gtest.h>

namespace phase::infrastructure::sfm {

TEST(VulkanLeastSquaresKernelSetTest, KeepsTheFieldsItIsGiven) {
  const std::uint32_t words[] = {1u, 2u, 3u};
  VulkanLeastSquaresKernelSet kernels;
  kernels.set_linearize(vulkan::VulkanSpirv(words, 3));
  kernels.set_back_substitution(vulkan::VulkanSpirv(words, 2));
  kernels.set_camera_size(6);
  kernels.set_shared_size(2);
  kernels.set_linearization_size(15);
  EXPECT_EQ(kernels.linearize().words(), words);
  EXPECT_EQ(kernels.linearize().word_count(), 3u);
  EXPECT_EQ(kernels.back_substitution().word_count(), 2u);
  EXPECT_EQ(kernels.camera_order().words(), nullptr);
  EXPECT_EQ(kernels.camera_size(), 6u);
  EXPECT_EQ(kernels.shared_size(), 2u);
  EXPECT_EQ(kernels.linearization_size(), 15u);
}

TEST(SparseLeastSquaresKernelsTest, BundleAdjustmentUsesTwoIntrinsicsUnknowns) {
  const VulkanLeastSquaresKernelSet kernels = SparseLeastSquaresKernels::BundleAdjustment();
  EXPECT_EQ(kernels.camera_size(), 6u);
  EXPECT_EQ(kernels.shared_size(), 2u);
  EXPECT_EQ(kernels.linearization_size(), 15u);
  EXPECT_GT(kernels.linearize().word_count(), 0u);
  EXPECT_GT(kernels.back_substitution().word_count(), 0u);
}

TEST(SparseLeastSquaresKernelsTest, TangentialDistortionUsesSixIntrinsicsUnknowns) {
  const VulkanLeastSquaresKernelSet kernels =
      SparseLeastSquaresKernels::BundleAdjustmentWithTangentialDistortion();
  EXPECT_EQ(kernels.camera_size(), 6u);
  EXPECT_EQ(kernels.shared_size(), 6u);
  EXPECT_EQ(kernels.linearization_size(), 23u);
}

TEST(SparseLeastSquaresKernelsTest, GlobalPositioningMovesCameraCentersWithOneSharedScale) {
  const VulkanLeastSquaresKernelSet kernels = SparseLeastSquaresKernels::GlobalPositioning();
  EXPECT_EQ(kernels.camera_size(), 3u);
  EXPECT_EQ(kernels.shared_size(), 1u);
  EXPECT_EQ(kernels.linearization_size(), 8u);
  EXPECT_GT(kernels.schur_camera_sums().word_count(), 0u);
}

}  // namespace phase::infrastructure::sfm
