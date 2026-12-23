#include "infrastructure/splat/training/splat_raster_passes_with_vulkan.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <stdexcept>

#include "domain/frame/rendered_image.h"
#include "domain/splat/adam_optimizer_state.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/splat_test_support.h"
#include "infrastructure/splat/training/gaussian_parameter_updater_with_vulkan.h"
#include "infrastructure/splat/training/splat_raster_test_support.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

using domain::frame::RenderedImage;

class SplatRasterPassesWithVulkanTest : public test_support::SplatRasterTestFixture {};

TEST_F(SplatRasterPassesWithVulkanTest, TheDeviceImageGradientHoldsFourPlanesOfTheRenderSize) {
  SplatRasterPassesWithVulkan passes(*device_);
  const vulkan::VulkanBuffer& device_gradient =
      passes.DeviceImageGradient(camera_.width(), camera_.height());
  EXPECT_GE(device_gradient.byte_count(),
            4 * static_cast<std::size_t>(camera_.width()) * camera_.height() * sizeof(float));
  EXPECT_EQ(&device_gradient, &passes.DeviceImageGradient(camera_.width(), camera_.height()));
}

TEST_F(SplatRasterPassesWithVulkanTest, TheForwardImageExistsOnlyAfterAComposite) {
  SplatRasterPassesWithVulkan passes(*device_);
  EXPECT_THROW(passes.forward_image(), std::logic_error);
  const std::unique_ptr<SplatPreparationPassWithVulkan> prepared = Prepare();
  const RenderedImage first = passes.Composite(*prepared, settings_);
  EXPECT_GE(passes.forward_image().byte_count(),
            4 * static_cast<std::size_t>(camera_.width()) * camera_.height() * sizeof(float));
  passes.ReleaseBuffers();
  EXPECT_THROW(passes.forward_image(), std::logic_error);
  EXPECT_TRUE(test_support::IsBitIdentical(first, passes.Composite(*prepared, settings_)));
}

TEST_F(SplatRasterPassesWithVulkanTest, RejectsAPreparedFrameOfAnotherSize) {
  SplatRasterPassesWithVulkan passes(*device_);
  const std::unique_ptr<SplatPreparationPassWithVulkan> prepared = Prepare();
  domain::splat::RenderSettings other_size = settings_;
  other_size.set_image_height(settings_.image_height() - 1);
  EXPECT_THROW(passes.Composite(*prepared, other_size), std::invalid_argument);
  EXPECT_THROW(passes.Contributions(*prepared, other_size, gaussians_.size(), LabelImage(),
                                    domain::splat::SplatContributionRowData(), kWeightBytes_),
               std::invalid_argument);
  const std::shared_ptr<vulkan::VulkanDevice> device(device_, [](vulkan::VulkanDevice*) {});
  GaussianParameterUpdaterWithVulkan updater(device);
  updater.Load(gaussians_, domain::splat::AdamOptimizerState{});
  EXPECT_THROW(passes.BackwardFromDeviceGradient(gaussians_, camera_, other_size, *prepared,
                                                 *updater.resident_gaussians()),
               std::invalid_argument);
}

}  // namespace phase::infrastructure::splat
