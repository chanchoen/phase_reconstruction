#ifndef TEST_UNIT_INFRASTRUCTURE_SPLAT_TRAINING_RESIDENT_GRADIENT_TEST_SUPPORT_H_
#define TEST_UNIT_INFRASTRUCTURE_SPLAT_TRAINING_RESIDENT_GRADIENT_TEST_SUPPORT_H_

#include <cstddef>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/spherical_harmonics_basis_calculator.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/splat/preparation/vulkan_resident_gaussians.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"

namespace phase::infrastructure::splat::test_support {
struct ResidentGradientColumns {
  static constexpr std::size_t kColorGradientColumn_ = VulkanResidentGaussians::kGeometryColumns_;
  static constexpr std::size_t kViewDirectionColumn_ = kColorGradientColumn_ + 3;
  static constexpr std::size_t kCompactColumns_ = kViewDirectionColumn_ + 3;
};

inline domain::splat::GaussianSetGradients ReadResidentGradients(
    vulkan::VulkanDevice& device, SplatPreparationResourcesWithVulkan& readback,
    const VulkanResidentGaussians& resident, int sh_degree) {
  using Columns = ResidentGradientColumns;
  const Eigen::Index count = resident.count();
  const std::size_t rows = static_cast<std::size_t>(count);
  const std::vector<float> values = ReadPreparationValues<float>(
      device, readback, *resident.gradients(), Columns::kCompactColumns_ * rows);
  domain::splat::GaussianSetGradients gradients;
  Eigen::MatrixXf& positions = gradients.positions();
  Eigen::MatrixXf& log_scales = gradients.log_scales();
  Eigen::MatrixXf& rotations = gradients.rotations();
  Eigen::VectorXf& logit_opacities = gradients.logit_opacities();
  Eigen::MatrixXf& sh_coefficients = gradients.sh_coefficients();
  positions.resize(count, 3);
  log_scales.resize(count, 3);
  rotations.resize(count, 4);
  logit_opacities.resize(count);
  sh_coefficients = Eigen::MatrixXf::Zero(count, resident.sh_column_count());
  const int basis_count = (sh_degree + 1) * (sh_degree + 1);
  for (std::size_t row = 0; row < rows; ++row) {
    const Eigen::Index index = static_cast<Eigen::Index>(row);
    for (Eigen::Index axis = 0; axis < 3; ++axis) {
      const std::size_t offset = static_cast<std::size_t>(axis) * rows + row;
      positions(index, axis) = values[VulkanResidentGaussians::kPositionColumn_ * rows + offset];
      log_scales(index, axis) = values[VulkanResidentGaussians::kLogScaleColumn_ * rows + offset];
    }
    for (Eigen::Index axis = 0; axis < 4; ++axis) {
      rotations(index, axis) =
          values[(VulkanResidentGaussians::kRotationColumn_ + static_cast<std::size_t>(axis)) *
                     rows +
                 row];
    }
    logit_opacities(index) = values[VulkanResidentGaussians::kLogitOpacityColumn_ * rows + row];
    Eigen::Vector3f color_gradient;
    Eigen::Vector3f direction;
    for (std::size_t axis = 0; axis < 3; ++axis) {
      color_gradient(static_cast<Eigen::Index>(axis)) =
          values[(Columns::kColorGradientColumn_ + axis) * rows + row];
      direction(static_cast<Eigen::Index>(axis)) =
          values[(Columns::kViewDirectionColumn_ + axis) * rows + row];
    }
    const core::geometry::SphericalHarmonicsBasisCalculator::BasisValues basis =
        core::geometry::SphericalHarmonicsBasisCalculator::Run(direction, sh_degree);
    for (int basis_index = 0; basis_index < basis_count; ++basis_index) {
      for (Eigen::Index channel = 0; channel < 3; ++channel) {
        sh_coefficients(index, 3 * basis_index + channel) =
            basis[static_cast<std::size_t>(basis_index)] * color_gradient(channel);
      }
    }
  }
  return gradients;
}

}  // namespace phase::infrastructure::splat::test_support

#endif  // TEST_UNIT_INFRASTRUCTURE_SPLAT_TRAINING_RESIDENT_GRADIENT_TEST_SUPPORT_H_
