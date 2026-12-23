#ifndef TEST_UNIT_INFRASTRUCTURE_SFM_VULKAN_SFM_VULKAN_TEST_SUPPORT_H_
#define TEST_UNIT_INFRASTRUCTURE_SFM_VULKAN_SFM_VULKAN_TEST_SUPPORT_H_

#include <memory>
#include <random>

#include "domain/sfm/sfm_reconstruction.h"
#include "infrastructure/sfm/sparse_mapper_with_global_positioning.h"
#include "infrastructure/sfm/vulkan/bundle_adjustment_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/global_positioning_solver_with_vulkan.h"
#include "infrastructure/sfm/vulkan/image_feature_extractor_with_vulkan.h"
#include "infrastructure/sfm/vulkan/image_feature_matcher_with_vulkan.h"
#include "infrastructure/sfm/vulkan/structure_from_motion_device.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"
#include "infrastructure/vulkan/vulkan_test_support.h"
#include "test_support/synthetic_sfm_scene.h"

namespace phase::infrastructure::sfm::test_support {

inline std::shared_ptr<vulkan::VulkanDevice> SharedSfmVulkanDevice() {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    return nullptr;
  }
  return std::shared_ptr<vulkan::VulkanDevice>(std::shared_ptr<vulkan::VulkanDevice>{}, device);
}

inline std::shared_ptr<StructureFromMotionDevice> MakeSharedSolverDevice() {
  return std::make_shared<StructureFromMotionDevice>(SharedSfmVulkanDevice());
}

inline std::shared_ptr<core::ports::ImageFeatureExtractor> MakeVulkanFeatureExtractor(
    std::shared_ptr<StructureFromMotionDevice> device) {
  return std::make_shared<ImageFeatureExtractorWithVulkan>(std::move(device));
}

inline std::shared_ptr<core::ports::ImageFeatureMatcher> MakeVulkanFeatureMatcher(
    std::shared_ptr<StructureFromMotionDevice> device) {
  return std::make_shared<ImageFeatureMatcherWithVulkan>(std::move(device));
}

inline std::shared_ptr<core::ports::SparseMapper> MakeVulkanSparseMapper(
    std::shared_ptr<StructureFromMotionDevice> device = MakeSharedSolverDevice()) {
  return std::make_shared<SparseMapperWithGlobalPositioning>(
      std::make_shared<GlobalPositioningSolverWithVulkan>(device),
      std::make_shared<BundleAdjustmentSolverWithVulkan>(device));
}

inline phase::test_support::SyntheticSfmScene DistortedScene() {
  phase::test_support::SyntheticSfmSceneOptions options;
  options.radial_distortion = 0.05;
  return phase::test_support::MakeSyntheticSfmScene(options);
}

inline domain::sfm::SfmReconstruction PerturbedReconstruction(
    const phase::test_support::SyntheticSfmScene& scene) {
  domain::sfm::SfmReconstruction reconstruction =
      phase::test_support::MakeSyntheticReconstruction(scene);
  std::mt19937 generator(5);
  std::uniform_real_distribution<double> unit(-1.0, 1.0);
  for (std::size_t image = 0; image < reconstruction.ImageCount(); ++image) {
    reconstruction.rotations_camera_from_world()[image] =
        Eigen::AngleAxisd(0.02 * unit(generator), Eigen::Vector3d::UnitY()).toRotationMatrix() *
        reconstruction.rotations_camera_from_world()[image];
    reconstruction.translations_camera_from_world().row(static_cast<Eigen::Index>(image)) +=
        0.05 * Eigen::RowVector3d(unit(generator), unit(generator), unit(generator));
  }
  for (Eigen::Index point = 0; point < reconstruction.point_positions().rows(); ++point) {
    reconstruction.point_positions().row(point) +=
        0.05 * Eigen::RowVector3d(unit(generator), unit(generator), unit(generator));
  }
  reconstruction.cameras()[0].params()[0] = 540.0;
  reconstruction.cameras()[0].params()[3] = 0.0;
  return reconstruction;
}

inline domain::sfm::SfmReconstruction RandomStartReconstruction(
    const phase::test_support::SyntheticSfmScene& scene) {
  domain::sfm::SfmReconstruction reconstruction =
      phase::test_support::MakeSyntheticReconstruction(scene);
  std::mt19937 generator(11);
  std::uniform_real_distribution<double> unit(-1.0, 1.0);
  for (Eigen::Index image = 0; image < reconstruction.translations_camera_from_world().rows();
       ++image) {
    const Eigen::Vector3d center(100.0 * unit(generator), 100.0 * unit(generator),
                                 100.0 * unit(generator));
    reconstruction.translations_camera_from_world().row(image) =
        (-reconstruction.rotations_camera_from_world()[static_cast<std::size_t>(image)] * center)
            .transpose();
  }
  for (Eigen::Index point = 0; point < reconstruction.point_positions().rows(); ++point) {
    reconstruction.point_positions().row(point) = Eigen::RowVector3d(
        100.0 * unit(generator), 100.0 * unit(generator), 100.0 * unit(generator));
  }
  return reconstruction;
}

inline Eigen::Vector3d CameraCenter(const domain::sfm::SfmReconstruction& reconstruction,
                                    std::size_t image) {
  return -reconstruction.rotations_camera_from_world()[image].transpose() *
         reconstruction.translations_camera_from_world()
             .row(static_cast<Eigen::Index>(image))
             .transpose();
}

inline double LargestShapeError(const domain::sfm::SfmReconstruction& solved,
                                const domain::sfm::SfmReconstruction& truth) {
  const std::size_t last = truth.ImageCount() - 1;
  const double scale = (CameraCenter(truth, 0) - CameraCenter(truth, last)).norm() /
                       (CameraCenter(solved, 0) - CameraCenter(solved, last)).norm();
  double largest = 0.0;
  for (std::size_t image = 1; image < last; ++image) {
    const double expected = (CameraCenter(truth, 0) - CameraCenter(truth, image)).norm();
    const double actual = scale * (CameraCenter(solved, 0) - CameraCenter(solved, image)).norm();
    largest = std::max(largest, std::abs(actual - expected) / expected);
  }
  return largest;
}

}  // namespace phase::infrastructure::sfm::test_support

#endif  // TEST_UNIT_INFRASTRUCTURE_SFM_VULKAN_SFM_VULKAN_TEST_SUPPORT_H_
