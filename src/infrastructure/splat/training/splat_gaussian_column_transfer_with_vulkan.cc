#include "infrastructure/splat/training/splat_gaussian_column_transfer_with_vulkan.h"

#include <cstring>
#include <stdexcept>

#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"

namespace phase::infrastructure::splat {

void SplatGaussianColumnTransferWithVulkan::Upload(
    vulkan::VulkanComputeRecording& recording, vulkan::VulkanBuffer& destination, std::size_t rows,
    const Eigen::MatrixXf& positions, const Eigen::MatrixXf& log_scales,
    const Eigen::MatrixXf& rotations, const Eigen::VectorXf& logit_opacities,
    const Eigen::MatrixXf& sh_coefficients) {
  const std::size_t column_bytes = rows * sizeof(float);
  recording.Upload(destination, positions.data(), positions.size() * sizeof(float),
                   VulkanResidentGaussians::kPositionColumn_ * column_bytes);
  recording.Upload(destination, log_scales.data(), log_scales.size() * sizeof(float),
                   VulkanResidentGaussians::kLogScaleColumn_ * column_bytes);
  recording.Upload(destination, rotations.data(), rotations.size() * sizeof(float),
                   VulkanResidentGaussians::kRotationColumn_ * column_bytes);
  recording.Upload(destination, logit_opacities.data(), logit_opacities.size() * sizeof(float),
                   VulkanResidentGaussians::kLogitOpacityColumn_ * column_bytes);
  recording.Upload(destination, sh_coefficients.data(), sh_coefficients.size() * sizeof(float),
                   VulkanResidentGaussians::kGeometryColumns_ * column_bytes);
}

void SplatGaussianColumnTransferWithVulkan::Unpack(const std::vector<float>& values,
                                                   std::size_t rows, Eigen::MatrixXf* positions,
                                                   Eigen::MatrixXf* log_scales,
                                                   Eigen::MatrixXf* rotations,
                                                   Eigen::VectorXf* logit_opacities,
                                                   Eigen::MatrixXf* sh_coefficients) {
  const std::size_t needed = (VulkanResidentGaussians::kGeometryColumns_ * rows) +
                             static_cast<std::size_t>(sh_coefficients->size());
  if (values.size() < needed) {
    throw std::invalid_argument("The Gaussian columns are shorter than the destination fields.");
  }
  std::memcpy(positions->data(), values.data() + VulkanResidentGaussians::kPositionColumn_ * rows,
              static_cast<std::size_t>(positions->size()) * sizeof(float));
  std::memcpy(log_scales->data(), values.data() + VulkanResidentGaussians::kLogScaleColumn_ * rows,
              static_cast<std::size_t>(log_scales->size()) * sizeof(float));
  std::memcpy(rotations->data(), values.data() + VulkanResidentGaussians::kRotationColumn_ * rows,
              static_cast<std::size_t>(rotations->size()) * sizeof(float));
  std::memcpy(logit_opacities->data(),
              values.data() + VulkanResidentGaussians::kLogitOpacityColumn_ * rows,
              static_cast<std::size_t>(logit_opacities->size()) * sizeof(float));
  std::memcpy(sh_coefficients->data(),
              values.data() + VulkanResidentGaussians::kGeometryColumns_ * rows,
              static_cast<std::size_t>(sh_coefficients->size()) * sizeof(float));
}

}  // namespace phase::infrastructure::splat
