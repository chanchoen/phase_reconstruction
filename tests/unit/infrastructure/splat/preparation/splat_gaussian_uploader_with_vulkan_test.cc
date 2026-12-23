#include "infrastructure/splat/preparation/splat_gaussian_uploader_with_vulkan.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include "infrastructure/splat/preparation/splat_preparation_test_support.h"
#include "infrastructure/splat/splat_test_support.h"
#include "infrastructure/vulkan/vulkan_test_support.h"

namespace phase::infrastructure::splat {

static domain::splat::GaussianSet MakeUploaderScene(int count, int sh_degree) {
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(sh_degree);
  for (int index = 0; index < count; ++index) {
    const float offset = static_cast<float>(index + 1);
    test_support::AppendGaussian(&gaussians, Eigen::Vector3f(offset, -offset, 2.0f * offset),
                                 0.1f * offset, 0.2f + 0.1f * offset,
                                 Eigen::Vector3f(0.1f * offset, 0.5f, 0.9f));
  }
  return gaussians;
}

static std::vector<float> ReadGaussianColumns(vulkan::VulkanDevice& device,
                                              SplatPreparationResourcesWithVulkan& resources,
                                              const SplatGaussianUploaderWithVulkan& uploader) {
  const vulkan::VulkanBuffer& gaussians =
      resources.Buffer(SplatPreparationResourcesWithVulkan::kGaussians, uploader.gaussian_bytes());
  return test_support::ReadPreparationValues<float>(device, resources, gaussians,
                                                    uploader.gaussian_bytes() / sizeof(float));
}

TEST(SplatGaussianUploaderWithVulkanTest, PartsLandColumnMajorAtTheirFirstRows) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatGaussianUploaderWithVulkan uploader(*device);
  const domain::splat::GaussianSet first = MakeUploaderScene(3, 1);
  domain::splat::GaussianSet second = MakeUploaderScene(2, 1);
  second.positions() *= 10.0f;
  uploader.UploadParts(resources, {&first, &second}, {0, 3});
  ASSERT_TRUE(uploader.has_gaussians());
  EXPECT_EQ(uploader.gaussian_count(), 5);
  EXPECT_EQ(uploader.sh_degree(), 1);
  EXPECT_EQ(uploader.sh_column_count(), 12);
  EXPECT_EQ(uploader.gaussian_bytes(), (11u + 12u) * 5u * sizeof(float));
  const std::vector<float> columns = ReadGaussianColumns(*device, resources, uploader);
  EXPECT_EQ(columns[0], first.positions()(0, 0));
  EXPECT_EQ(columns[3], second.positions()(0, 0));
  EXPECT_EQ(columns[VulkanResidentGaussians::kLogitOpacityColumn_ * 5 + 4],
            second.logit_opacities()(1));
  EXPECT_EQ(columns[VulkanResidentGaussians::kGeometryColumns_ * 5 + 1],
            first.sh_coefficients()(1, 0));
}

TEST(SplatGaussianUploaderWithVulkanTest, InconsistentPartsAreRejected) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatGaussianUploaderWithVulkan uploader(*device);
  const domain::splat::GaussianSet first = MakeUploaderScene(3, 1);
  const domain::splat::GaussianSet second = MakeUploaderScene(2, 2);
  EXPECT_THROW(uploader.UploadParts(resources, {&first, &second}, {0, 3}), std::invalid_argument);
  EXPECT_THROW(uploader.UploadParts(resources, {&first}, {1}), std::invalid_argument);
  EXPECT_FALSE(uploader.has_gaussians());
}

TEST(SplatGaussianUploaderWithVulkanTest, ReservedRowsTakePagesWithAnInvalidTail) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatPreparationResourcesWithVulkan resources(*device);
  SplatGaussianUploaderWithVulkan uploader(*device);
  EXPECT_THROW(SplatGaussianUploaderWithVulkan::ValidateReservation(4, 4), std::invalid_argument);
  uploader.ReserveRows(resources, 8, 0);
  EXPECT_TRUE(std::isnan(ReadGaussianColumns(*device, resources, uploader)[0]));
  const domain::splat::GaussianSet full = MakeUploaderScene(4, 0);
  uploader.UploadPages(resources, {{4, &full}}, 4);
  const domain::splat::GaussianSet page = MakeUploaderScene(2, 0);
  const std::vector<std::pair<int, const domain::splat::GaussianSet*>> pages = {{4, &page}};
  uploader.ValidatePages(pages, 4);
  uploader.UploadPages(resources, pages, 4);
  const std::vector<float> columns = ReadGaussianColumns(*device, resources, uploader);
  const std::size_t opacity_column = VulkanResidentGaussians::kLogitOpacityColumn_ * 8;
  EXPECT_EQ(columns[4], page.positions()(0, 0));
  EXPECT_EQ(columns[opacity_column + 4], page.logit_opacities()(0));
  EXPECT_EQ(columns[opacity_column + 5], page.logit_opacities()(1));
  EXPECT_TRUE(std::isnan(columns[opacity_column + 6]));
  EXPECT_TRUE(std::isnan(columns[opacity_column + 7]));
  EXPECT_TRUE(std::isnan(columns[opacity_column + 3]));
  EXPECT_THROW(uploader.ValidatePages(pages, 5), std::invalid_argument);
}

TEST(SplatGaussianUploaderWithVulkanTest, FramesNeedGaussiansFirst) {
  vulkan::VulkanDevice* device = vulkan::test_support::SharedVulkanRenderDevice();
  if (device == nullptr) {
    GTEST_SKIP() << vulkan::test_support::SharedVulkanUnavailableReason();
  }
  SplatGaussianUploaderWithVulkan uploader(*device);
  const domain::frame::PinholeCamera camera = test_support::MakeCamera(32, 24, 30.0f);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  EXPECT_THROW(uploader.ValidateFrame(camera, settings), std::logic_error);
  VulkanResidentGaussians resident;
  EXPECT_THROW(SplatGaussianUploaderWithVulkan::ValidateResident(resident), std::invalid_argument);
}

}  // namespace phase::infrastructure::splat
