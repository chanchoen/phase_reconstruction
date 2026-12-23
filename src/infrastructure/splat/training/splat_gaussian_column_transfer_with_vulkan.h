#ifndef INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_GAUSSIAN_COLUMN_TRANSFER_WITH_VULKAN_H_
#define INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_GAUSSIAN_COLUMN_TRANSFER_WITH_VULKAN_H_

#include <cstddef>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"

namespace phase::infrastructure::splat {

class SplatGaussianColumnTransferWithVulkan {
 public:
  static void Upload(vulkan::VulkanComputeRecording& recording, vulkan::VulkanBuffer& destination,
                     std::size_t rows, const Eigen::MatrixXf& positions,
                     const Eigen::MatrixXf& log_scales, const Eigen::MatrixXf& rotations,
                     const Eigen::VectorXf& logit_opacities,
                     const Eigen::MatrixXf& sh_coefficients);
  static void Unpack(const std::vector<float>& values, std::size_t rows, Eigen::MatrixXf* positions,
                     Eigen::MatrixXf* log_scales, Eigen::MatrixXf* rotations,
                     Eigen::VectorXf* logit_opacities, Eigen::MatrixXf* sh_coefficients);
};

}  // namespace phase::infrastructure::splat

#endif  // INFRASTRUCTURE_SPLAT_TRAINING_SPLAT_GAUSSIAN_COLUMN_TRANSFER_WITH_VULKAN_H_
