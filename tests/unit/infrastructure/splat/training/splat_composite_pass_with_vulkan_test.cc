#include "infrastructure/splat/training/splat_composite_pass_with_vulkan.h"

#include <gtest/gtest.h>

#include <memory>

#include "core/ports/reconstruction/splat_rasterizer.h"
#include "domain/frame/rendered_image.h"
#include "infrastructure/splat/preparation/splat_preparation_pass_with_vulkan.h"
#include "infrastructure/splat/splat_test_support.h"
#include "infrastructure/splat/training/splat_raster_resources_with_vulkan.h"
#include "infrastructure/splat/training/splat_raster_test_support.h"
#include "infrastructure/vulkan/vulkan_test_support.h"
#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"

namespace phase::infrastructure::splat {

using domain::frame::RenderedImage;

class SplatCompositePassWithVulkanTest : public test_support::SplatRasterTestFixture {};

TEST_F(SplatCompositePassWithVulkanTest, CompositeMatchesTheCpuReference) {
  SplatRasterResourcesWithVulkan resources(*device_);
  SplatCompositePassWithVulkan composite(*device_, resources);
  const std::unique_ptr<SplatPreparationPassWithVulkan> prepared = Prepare();
  const RenderedImage image = composite.Run(*prepared, settings_);
  infrastructure::rendering::SplatRasterizerWithCpuReference cpu;
  const core::ports::SplatRasterizerForwardResult reference =
      *cpu.Forward(gaussians_, camera_, settings_);
  EXPECT_LE(test_support::CompareImages(reference.image(), image).max_absolute, kImageTolerance_);
}

TEST_F(SplatCompositePassWithVulkanTest, BandedCompositesAreBitIdentical) {
  SplatRasterResourcesWithVulkan resources(*device_);
  SplatCompositePassWithVulkan composite(*device_, resources);
  const std::unique_ptr<SplatPreparationPassWithVulkan> whole = Prepare();
  const RenderedImage whole_image = composite.Run(*whole, settings_);
  const std::unique_ptr<SplatPreparationPassWithVulkan> banded = Prepare(1);
  EXPECT_EQ(whole->band_count(), 1);
  EXPECT_GT(banded->band_count(), 1);
  EXPECT_TRUE(test_support::IsBitIdentical(whole_image, composite.Run(*banded, settings_)));
}

}  // namespace phase::infrastructure::splat
