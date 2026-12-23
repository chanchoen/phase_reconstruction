#include "domain/splat/render_settings.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

namespace phase::domain::splat {

static RenderSettings SettingsOf(int width, int height) {
  RenderSettings settings;
  settings.set_image_width(width);
  settings.set_image_height(height);
  return settings;
}

TEST(RenderSettingsTest, StartsWithoutAnImageAndTheUsualAlphaLimits) {
  const RenderSettings settings;
  EXPECT_EQ(settings.image_width(), 0);
  EXPECT_EQ(settings.image_height(), 0);
  EXPECT_TRUE(settings.background_rgb().isZero());
  EXPECT_FLOAT_EQ(settings.min_alpha(), 1.0f / 255.0f);
  EXPECT_FLOAT_EQ(settings.max_alpha(), 0.99f);
  EXPECT_FLOAT_EQ(settings.transmittance_epsilon(), 1e-4f);
  EXPECT_EQ(settings.max_sh_degree(), 3);
  EXPECT_FALSE(settings.collects_densify_gradients());
  EXPECT_FALSE(settings.collects_removal_cost());
  EXPECT_TRUE(settings.collects_camera_pose_gradient());
  EXPECT_FALSE(settings.scores_structure());
  EXPECT_FLOAT_EQ(settings.structure_min_opacity(), 0.1f);
  EXPECT_FLOAT_EQ(settings.structure_view_gradient(), 0.0f);
  EXPECT_EQ(settings.structure_seed(), 0u);
  EXPECT_FALSE(settings.IsValid()) << "an image needs a size";
}

TEST(RenderSettingsTest, KeepsTheFieldsItIsGiven) {
  RenderSettings settings;
  settings.set_image_width(64);
  settings.set_image_height(48);
  settings.set_background_rgb(Eigen::Vector3f(0.1f, 0.2f, 0.3f));
  settings.set_min_alpha(0.01f);
  settings.set_max_alpha(0.95f);
  settings.set_transmittance_epsilon(1e-3f);
  settings.set_max_sh_degree(1);
  settings.set_collects_densify_gradients(true);
  settings.set_collects_removal_cost(true);
  settings.set_collects_camera_pose_gradient(false);
  settings.set_scores_structure(true);
  settings.set_structure_min_opacity(0.2f);
  settings.set_structure_view_gradient(0.5f);
  settings.set_structure_seed(std::uint32_t{9});
  EXPECT_EQ(settings.image_width(), 64);
  EXPECT_EQ(settings.image_height(), 48);
  EXPECT_EQ(settings.background_rgb(), Eigen::Vector3f(0.1f, 0.2f, 0.3f));
  EXPECT_FLOAT_EQ(settings.min_alpha(), 0.01f);
  EXPECT_FLOAT_EQ(settings.max_alpha(), 0.95f);
  EXPECT_FLOAT_EQ(settings.transmittance_epsilon(), 1e-3f);
  EXPECT_EQ(settings.max_sh_degree(), 1);
  EXPECT_TRUE(settings.collects_densify_gradients());
  EXPECT_TRUE(settings.collects_removal_cost());
  EXPECT_FALSE(settings.collects_camera_pose_gradient());
  EXPECT_TRUE(settings.scores_structure());
  EXPECT_FLOAT_EQ(settings.structure_min_opacity(), 0.2f);
  EXPECT_FLOAT_EQ(settings.structure_view_gradient(), 0.5f);
  EXPECT_EQ(settings.structure_seed(), 9u);
  EXPECT_TRUE(settings.IsValid());
  settings.background_rgb().x() = 1.0f;
  EXPECT_FLOAT_EQ(settings.background_rgb().x(), 1.0f);
}

TEST(RenderSettingsTest, RejectsOutOfRangeLimits) {
  RenderSettings settings = SettingsOf(4, 4);
  EXPECT_TRUE(settings.IsValid());
  settings.set_max_alpha(1.5f);
  EXPECT_FALSE(settings.IsValid());
  settings = SettingsOf(4, 4);
  settings.set_min_alpha(-0.1f);
  EXPECT_FALSE(settings.IsValid());
  settings = SettingsOf(4, 4);
  settings.set_transmittance_epsilon(-1.0f);
  EXPECT_FALSE(settings.IsValid());
  settings = SettingsOf(4, 4);
  settings.set_max_sh_degree(-1);
  EXPECT_FALSE(settings.IsValid());
  settings = SettingsOf(4, 4);
  settings.background_rgb().y() = std::numeric_limits<float>::infinity();
  EXPECT_FALSE(settings.IsValid());
}

}  // namespace phase::domain::splat
