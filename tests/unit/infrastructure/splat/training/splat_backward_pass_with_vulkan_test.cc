#include "infrastructure/splat/training/splat_backward_pass_with_vulkan.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/ports/reconstruction/splat_rasterizer.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/adam_optimizer_state.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_preparation_resources_with_vulkan.h"
#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/splat/splat_test_support.h"
#include "infrastructure/splat/training/gaussian_parameter_updater_with_vulkan.h"
#include "infrastructure/splat/training/resident_gradient_test_support.h"
#include "infrastructure/splat/training/splat_composite_pass_with_vulkan.h"
#include "infrastructure/splat/training/splat_raster_resources_with_vulkan.h"
#include "infrastructure/splat/training/splat_raster_test_support.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/vulkan_test_support.h"
#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"

namespace phase::infrastructure::splat {

using domain::frame::RenderedImage;
using domain::splat::GaussianSetGradients;

class SplatBackwardPassWithVulkanTest : public test_support::SplatRasterTestFixture {
 protected:
  void UploadImageGradient(SplatRasterResourcesWithVulkan& resources,
                           const RenderedImage& image_gradient) const {
    const std::size_t plane_bytes =
        static_cast<std::size_t>(image_gradient.red().size()) * sizeof(float);
    vulkan::VulkanBuffer& destination =
        resources.Buffer(SplatRasterResourcesWithVulkan::kImageGradient,
                         SplatRasterResourcesWithVulkan::kImagePlanes_ * plane_bytes);
    vulkan::VulkanComputeRecording recording(*device_, resources.frames(), resources.uploads());
    const Eigen::MatrixXf* planes[] = {&image_gradient.red(), &image_gradient.green(),
                                       &image_gradient.blue(), &image_gradient.alpha()};
    for (std::size_t plane = 0; plane < SplatRasterResourcesWithVulkan::kImagePlanes_; ++plane) {
      recording.Upload(destination, planes[plane]->data(), plane_bytes, plane * plane_bytes);
    }
    recording.SubmitAndWait();
  }
};

TEST_F(SplatBackwardPassWithVulkanTest, BackwardMatchesTheCpuReference) {
  SplatRasterResourcesWithVulkan resources(*device_);
  SplatCompositePassWithVulkan composite(*device_, resources);
  SplatBackwardPassWithVulkan backward(*device_, resources);
  const std::unique_ptr<SplatPreparationPassWithVulkan> prepared = Prepare();
  composite.Run(*prepared, settings_);
  const RenderedImage image_gradient =
      test_support::MakeRandomImageGradient(camera_.width(), camera_.height(), 13u, true);
  UploadImageGradient(resources, image_gradient);
  const std::shared_ptr<vulkan::VulkanDevice> device(device_, [](vulkan::VulkanDevice*) {});
  GaussianParameterUpdaterWithVulkan updater(device);
  updater.Load(gaussians_, domain::splat::AdamOptimizerState{});
  const VulkanResidentGaussians& resident = *updater.resident_gaussians();
  const GaussianSetGradients backward_result =
      backward.Run(gaussians_, camera_, settings_, *prepared, resident);
  SplatPreparationResourcesWithVulkan readback(*device_);
  GaussianSetGradients gradients = test_support::ReadResidentGradients(
      *device_, readback, resident, std::min(gaussians_.sh_degree(), settings_.max_sh_degree()));
  gradients.set_camera_pose(backward_result.camera_pose());
  const std::vector<float> mean_pixels = test_support::ReadPreparationValues<float>(
      *device_, readback, resources.Buffer(SplatRasterResourcesWithVulkan::kMeanPixels, 0),
      2 * static_cast<std::size_t>(gaussians_.size()));
  gradients.mean_pixels() =
      Eigen::Map<const Eigen::MatrixXf>(mean_pixels.data(), gaussians_.size(), 2);
  infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
  const core::ports::SplatRasterizerForwardResult forward =
      *cpu.Forward(gaussians_, camera_, settings_);
  const GaussianSetGradients reference =
      *cpu.Backward(gaussians_, camera_, settings_, forward.cache(), image_gradient);
  EXPECT_TRUE(gradients.IsValid());
  EXPECT_GT(gradients.mean_pixels().cwiseAbs().maxCoeff(), 0.0f);
  EXPECT_GT(reference.positions().cwiseAbs().maxCoeff(), 0.0f);
  ExpectGradientsMatch(reference, gradients);
}

}  // namespace phase::infrastructure::splat
