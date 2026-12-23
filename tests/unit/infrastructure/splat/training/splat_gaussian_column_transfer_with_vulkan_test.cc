#include "infrastructure/splat/training/splat_gaussian_column_transfer_with_vulkan.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

class SplatGaussianColumnTransferWithVulkanTest : public ::testing::Test {
 protected:
  static constexpr Eigen::Index kRows_ = 2;
  static constexpr Eigen::Index kShColumns_ = 3;

  void SetUp() override {
    positions_ = Eigen::MatrixXf::Constant(kRows_, 3, 1.0f);
    log_scales_ = Eigen::MatrixXf::Constant(kRows_, 3, 2.0f);
    rotations_ = Eigen::MatrixXf::Constant(kRows_, 4, 3.0f);
    logit_opacities_ = Eigen::VectorXf::Constant(kRows_, 4.0f);
    sh_coefficients_ = Eigen::MatrixXf::Constant(kRows_, kShColumns_, 5.0f);
    positions_(1, 2) = -1.0f;
    sh_coefficients_(0, 1) = -5.0f;
  }

  std::size_t ColumnCount() const {
    return VulkanResidentGaussians::kGeometryColumns_ + static_cast<std::size_t>(kShColumns_);
  }

  Eigen::MatrixXf positions_;
  Eigen::MatrixXf log_scales_;
  Eigen::MatrixXf rotations_;
  Eigen::VectorXf logit_opacities_;
  Eigen::MatrixXf sh_coefficients_;
};

TEST_F(SplatGaussianColumnTransferWithVulkanTest, UnpackReadsEachFieldFromItsNamedColumn) {
  const std::size_t rows = static_cast<std::size_t>(kRows_);
  std::vector<float> values(ColumnCount() * rows, 0.0f);
  values[VulkanResidentGaussians::kLogScaleColumn_ * rows + 1] = 7.0f;
  values[VulkanResidentGaussians::kLogitOpacityColumn_ * rows] = 8.0f;
  values[VulkanResidentGaussians::kGeometryColumns_ * rows + 3] = 9.0f;
  Eigen::MatrixXf positions(kRows_, 3);
  Eigen::MatrixXf log_scales(kRows_, 3);
  Eigen::MatrixXf rotations(kRows_, 4);
  Eigen::VectorXf logit_opacities(kRows_);
  Eigen::MatrixXf sh_coefficients(kRows_, kShColumns_);

  SplatGaussianColumnTransferWithVulkan::Unpack(values, rows, &positions, &log_scales, &rotations,
                                                &logit_opacities, &sh_coefficients);

  EXPECT_EQ(log_scales(1, 0), 7.0f);
  EXPECT_EQ(logit_opacities(0), 8.0f);
  EXPECT_EQ(sh_coefficients(1, 1), 9.0f);
  EXPECT_EQ(positions(0, 0), 0.0f);
}

TEST_F(SplatGaussianColumnTransferWithVulkanTest, UnpackRejectsTooFewValues) {
  const std::vector<float> values(3, 0.0f);

  EXPECT_THROW(SplatGaussianColumnTransferWithVulkan::Unpack(
                   values, static_cast<std::size_t>(kRows_), &positions_, &log_scales_, &rotations_,
                   &logit_opacities_, &sh_coefficients_),
               std::invalid_argument);
}

TEST_F(SplatGaussianColumnTransferWithVulkanTest, UploadThenUnpackRoundTripsEveryField) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  const std::size_t rows = static_cast<std::size_t>(kRows_);
  const std::size_t bytes = ColumnCount() * rows * sizeof(float);
  vulkan::VulkanBuffer target(device->allocator(), bytes,
                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                  VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
                                  VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                              vulkan::VulkanMemoryKind::kDeviceLocal);
  const vulkan::VulkanBuffer readback(device->allocator(), bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                      vulkan::VulkanMemoryKind::kHostReadback);
  vulkan::VulkanFrameRing frames(device->queue(), 1);
  vulkan::VulkanStagingRing uploads(device->allocator(), vulkan::VulkanMemoryKind::kHostUpload);
  vulkan::VulkanComputeRecording recording(*device, frames, uploads);
  SplatGaussianColumnTransferWithVulkan::Upload(recording, target, rows, positions_, log_scales_,
                                                rotations_, logit_opacities_, sh_coefficients_);
  recording.Copy(target, readback, bytes);
  recording.MakeHostReadable(readback);
  recording.SubmitAndWait();
  std::vector<float> values(bytes / sizeof(float));
  readback.Read(values.data(), bytes);
  Eigen::MatrixXf positions(kRows_, 3);
  Eigen::MatrixXf log_scales(kRows_, 3);
  Eigen::MatrixXf rotations(kRows_, 4);
  Eigen::VectorXf logit_opacities(kRows_);
  Eigen::MatrixXf sh_coefficients(kRows_, kShColumns_);

  SplatGaussianColumnTransferWithVulkan::Unpack(values, rows, &positions, &log_scales, &rotations,
                                                &logit_opacities, &sh_coefficients);

  EXPECT_EQ(positions, positions_);
  EXPECT_EQ(log_scales, log_scales_);
  EXPECT_EQ(rotations, rotations_);
  EXPECT_EQ(logit_opacities, logit_opacities_);
  EXPECT_EQ(sh_coefficients, sh_coefficients_);
  EXPECT_EQ(device->validation_error_count(), 0) << vulkan::test_support::ValidationReport(*device);
}

}  // namespace phase::infrastructure::splat
