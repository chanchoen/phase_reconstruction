#include "domain/frame/optimization_view.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "domain/frame/rgb_image.h"

namespace phase::domain::frame {

static PinholeCamera MakeCamera() {
  PinholeCamera camera;
  camera.set_width(4);
  camera.set_height(3);
  camera.set_fx(5.0f);
  camera.set_fy(5.0f);
  return camera;
}

TEST(OptimizationViewTest, StartsEmptyAndNeedsACamera) {
  const OptimizationView view;
  EXPECT_EQ(view.camera(), PinholeCamera());
  EXPECT_EQ(view.loss_weight().size(), 0);
  EXPECT_EQ(view.depth().size(), 0);
  EXPECT_EQ(view.image().width(), 0);
  EXPECT_FALSE(view.IsValid());
}

TEST(OptimizationViewTest, KeepsTheFieldsItIsGiven) {
  ViewImage image;
  image.set_width(4);
  OptimizationView view;
  view.set_camera(MakeCamera());
  view.set_loss_weight(LossWeightPlane::Ones(3, 4));
  view.set_depth(Eigen::MatrixXf::Constant(3, 4, 2.0f));
  view.set_image(image);
  EXPECT_EQ(view.camera(), MakeCamera());
  EXPECT_EQ(view.loss_weight(), LossWeightPlane::Ones(3, 4));
  EXPECT_EQ(view.depth(), Eigen::MatrixXf::Constant(3, 4, 2.0f));
  EXPECT_EQ(view.image().width(), 4);
  const std::shared_ptr<const Eigen::MatrixXf> shared = view.depth_map();
  OptimizationView copy = view;
  EXPECT_EQ(copy.depth_map(), shared) << "a copy shares the depth map";
  copy.set_depth(Eigen::MatrixXf());
  EXPECT_EQ(copy.depth_map(), nullptr);
  EXPECT_EQ(copy.depth().size(), 0);
}

TEST(OptimizationViewTest, WeightAndImageMustFitTheCamera) {
  OptimizationView view;
  view.set_camera(MakeCamera());
  EXPECT_TRUE(view.IsValid());
  view.set_loss_weight(LossWeightPlane::Zero(4, 3));
  EXPECT_FALSE(view.IsValid());
  view.set_loss_weight(LossWeightPlane::Zero(3, 4));
  EXPECT_TRUE(view.IsValid());
  std::shared_ptr<RgbImage> codes = std::make_shared<RgbImage>();
  codes->set_width(2);
  codes->set_height(2);
  codes->set_pixels(std::vector<std::uint8_t>(12, 0));
  view.image().set_width(2);
  view.image().set_height(2);
  view.image().set_codes(codes);
  EXPECT_FALSE(view.IsValid());
}

}  // namespace phase::domain::frame
