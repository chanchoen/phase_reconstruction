#include "domain/splat/projected_splat.h"

#include <gtest/gtest.h>

#include <limits>
#include <vector>

namespace phase::domain::splat {

TEST(GaussianScreenExtentTest, StartsHiddenAtTheOrigin) {
  const GaussianScreenExtent extent;
  EXPECT_TRUE(extent.pixel_min().isZero());
  EXPECT_TRUE(extent.pixel_max().isZero());
  EXPECT_TRUE(extent.tile_min().isZero());
  EXPECT_TRUE(extent.tile_max().isZero());
  EXPECT_FALSE(extent.is_visible());
  EXPECT_TRUE(extent.IsValid());
}

TEST(GaussianScreenExtentTest, KeepsTheFieldsItIsGiven) {
  GaussianScreenExtent extent;
  extent.set_pixel_min(Eigen::Vector2i(1, 2));
  extent.set_pixel_max(Eigen::Vector2i(30, 40));
  extent.set_tile_min(Eigen::Vector2i(0, 0));
  extent.set_tile_max(Eigen::Vector2i(1, 2));
  extent.set_is_visible(true);
  EXPECT_EQ(extent.pixel_min(), Eigen::Vector2i(1, 2));
  EXPECT_EQ(extent.pixel_max(), Eigen::Vector2i(30, 40));
  EXPECT_EQ(extent.tile_min(), Eigen::Vector2i(0, 0));
  EXPECT_EQ(extent.tile_max(), Eigen::Vector2i(1, 2));
  EXPECT_TRUE(extent.is_visible());
  EXPECT_TRUE(extent.IsValid());
  extent.pixel_max().x() = 31;
  EXPECT_EQ(extent.pixel_max().x(), 31);
}

TEST(GaussianScreenExtentTest, AVisibleExtentNeedsOrderedCorners) {
  GaussianScreenExtent extent;
  extent.set_pixel_min(Eigen::Vector2i(5, 5));
  EXPECT_TRUE(extent.IsValid()) << "a hidden extent is not checked";
  extent.set_is_visible(true);
  EXPECT_FALSE(extent.IsValid());
  extent.set_pixel_max(Eigen::Vector2i(5, 5));
  EXPECT_TRUE(extent.IsValid());
  extent.set_tile_min(Eigen::Vector2i(1, 0));
  EXPECT_FALSE(extent.IsValid());
}

TEST(ProjectedSplatTest, StartsHiddenAtTheOrigin) {
  const ProjectedSplat splat;
  EXPECT_TRUE(splat.mean_pixel().isZero());
  EXPECT_TRUE(splat.conic().isZero());
  EXPECT_FLOAT_EQ(splat.opacity(), 0.0f);
  EXPECT_FLOAT_EQ(splat.opacity_compensation(), 0.0f);
  EXPECT_TRUE(splat.color().isZero());
  EXPECT_FLOAT_EQ(splat.depth(), 0.0f);
  EXPECT_FALSE(splat.extent().is_visible());
  EXPECT_FALSE(splat.is_visible());
  EXPECT_TRUE(splat.IsValid());
}

TEST(ProjectedSplatTest, KeepsTheFieldsItIsGiven) {
  GaussianScreenExtent extent;
  extent.set_is_visible(true);
  ProjectedSplat splat;
  splat.set_mean_pixel(Eigen::Vector2f(1.0f, 2.0f));
  splat.set_conic(Eigen::Vector3f(0.5f, 0.1f, 0.5f));
  splat.set_opacity(0.8f);
  splat.set_opacity_compensation(0.9f);
  splat.set_color(Eigen::Vector3f(0.1f, 0.2f, 0.3f));
  splat.set_depth(4.0f);
  splat.set_extent(extent);
  splat.set_is_visible(true);
  EXPECT_EQ(splat.mean_pixel(), Eigen::Vector2f(1.0f, 2.0f));
  EXPECT_EQ(splat.conic(), Eigen::Vector3f(0.5f, 0.1f, 0.5f));
  EXPECT_FLOAT_EQ(splat.opacity(), 0.8f);
  EXPECT_FLOAT_EQ(splat.opacity_compensation(), 0.9f);
  EXPECT_EQ(splat.color(), Eigen::Vector3f(0.1f, 0.2f, 0.3f));
  EXPECT_FLOAT_EQ(splat.depth(), 4.0f);
  EXPECT_TRUE(splat.extent().is_visible());
  EXPECT_TRUE(splat.is_visible());
  EXPECT_TRUE(splat.IsValid());
  splat.extent().tile_max().y() = 3;
  splat.color().z() = 0.4f;
  EXPECT_EQ(splat.extent().tile_max().y(), 3);
  EXPECT_FLOAT_EQ(splat.color().z(), 0.4f);
}

TEST(ProjectedSplatTest, AVisibleSplatNeedsAFiniteMeanConicAndValidExtent) {
  ProjectedSplat splat;
  splat.set_mean_pixel(Eigen::Vector2f(std::numeric_limits<float>::quiet_NaN(), 0.0f));
  EXPECT_TRUE(splat.IsValid()) << "a hidden splat is not checked";
  splat.set_is_visible(true);
  EXPECT_FALSE(splat.IsValid());
  splat.set_mean_pixel(Eigen::Vector2f::Zero());
  EXPECT_TRUE(splat.IsValid());
  splat.extent().set_is_visible(true);
  splat.extent().set_pixel_min(Eigen::Vector2i(1, 1));
  EXPECT_FALSE(splat.IsValid());
}

TEST(RasterizationCacheTest, StartsEmptyAndValid) {
  const RasterizationCache cache;
  EXPECT_EQ(cache.image_width(), 0);
  EXPECT_EQ(cache.image_height(), 0);
  EXPECT_TRUE(cache.projected_splats().empty());
  EXPECT_TRUE(cache.depth_sorted_splats().empty());
  EXPECT_TRUE(cache.pixel_list_offsets().empty());
  EXPECT_TRUE(cache.pixel_list_splats().empty());
  EXPECT_TRUE(cache.processed_counts().empty());
  EXPECT_EQ(cache.final_transmittance().size(), 0);
  EXPECT_TRUE(cache.IsValid());
}

TEST(RasterizationCacheTest, KeepsTheFieldsItIsGiven) {
  const Eigen::MatrixXf final_transmittance = Eigen::MatrixXf::Constant(1, 2, 0.5f);
  RasterizationCache cache;
  cache.set_image_width(2);
  cache.set_image_height(1);
  cache.set_projected_splats(std::vector<ProjectedSplat>(2));
  cache.set_depth_sorted_splats({1, 0});
  cache.set_pixel_list_offsets({0, 1, 2});
  cache.set_pixel_list_splats({1, 0});
  cache.set_processed_counts({1, 1});
  cache.set_final_transmittance(final_transmittance);
  EXPECT_EQ(cache.image_width(), 2);
  EXPECT_EQ(cache.image_height(), 1);
  EXPECT_EQ(cache.projected_splats().size(), 2u);
  EXPECT_EQ(cache.depth_sorted_splats(), (std::vector<int>{1, 0}));
  EXPECT_EQ(cache.pixel_list_offsets(), (std::vector<int>{0, 1, 2}));
  EXPECT_EQ(cache.pixel_list_splats(), (std::vector<int>{1, 0}));
  EXPECT_EQ(cache.processed_counts(), (std::vector<int>{1, 1}));
  EXPECT_EQ(cache.final_transmittance(), final_transmittance);
  EXPECT_TRUE(cache.IsValid());
  cache.projected_splats().emplace_back();
  cache.final_transmittance()(0, 0) = 0.25f;
  EXPECT_EQ(cache.projected_splats().size(), 3u);
  EXPECT_FLOAT_EQ(cache.final_transmittance()(0, 0), 0.25f);
}

TEST(RasterizationCacheTest, PerPixelListsMustMatchTheImageSize) {
  RasterizationCache cache;
  cache.set_image_width(2);
  cache.set_image_height(2);
  cache.set_pixel_list_offsets({0, 0, 0, 0});
  EXPECT_FALSE(cache.IsValid());
  cache.set_pixel_list_offsets({0, 0, 0, 0, 0});
  EXPECT_TRUE(cache.IsValid());
  cache.set_processed_counts({0, 0, 0});
  EXPECT_FALSE(cache.IsValid());
  cache.set_processed_counts({});
  cache.set_depth_sorted_splats({0});
  EXPECT_FALSE(cache.IsValid()) << "more sorted entries than projected splats";
  cache.set_image_width(-1);
  cache.set_depth_sorted_splats({});
  cache.set_pixel_list_offsets({});
  EXPECT_FALSE(cache.IsValid());
}

}  // namespace phase::domain::splat
