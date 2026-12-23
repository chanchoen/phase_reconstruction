#ifndef TEST_UNIT_TEST_SUPPORT_DEPTH_WALL_SCENE_H_
#define TEST_UNIT_TEST_SUPPORT_DEPTH_WALL_SCENE_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/optimization_view.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/view_image.h"

namespace phase::test_support {

struct DepthWallScene {
  static constexpr int kWidth_ = 64;
  static constexpr int kHeight_ = 48;
  static constexpr float kFocalLength_ = 64.0f;
  static constexpr float kWallDepth_ = 2.0f;
  static constexpr float kViewSpacing_ = 0.1f;
  static constexpr std::uint8_t kRed_ = 120;
  static constexpr std::uint8_t kGreen_ = 80;
  static constexpr std::uint8_t kBlue_ = 40;
  static constexpr int kPointColumns_ = 13;
  static constexpr int kPointRows_ = 9;
  static constexpr float kPointSpacing_ = 0.17f;
};

inline std::vector<domain::frame::OptimizationView> MakeDepthWallViews(std::size_t count) {
  std::shared_ptr<domain::frame::RgbImage> codes = std::make_shared<domain::frame::RgbImage>();
  codes->set_width(DepthWallScene::kWidth_);
  codes->set_height(DepthWallScene::kHeight_);
  for (int pixel = 0; pixel < DepthWallScene::kWidth_ * DepthWallScene::kHeight_; ++pixel) {
    codes->pixels().push_back(DepthWallScene::kRed_);
    codes->pixels().push_back(DepthWallScene::kGreen_);
    codes->pixels().push_back(DepthWallScene::kBlue_);
  }
  std::vector<domain::frame::OptimizationView> views(count);
  for (std::size_t index = 0; index < count; ++index) {
    domain::frame::PinholeCamera& camera = views[index].camera();
    camera.set_width(DepthWallScene::kWidth_);
    camera.set_height(DepthWallScene::kHeight_);
    camera.set_fx(DepthWallScene::kFocalLength_);
    camera.set_fy(DepthWallScene::kFocalLength_);
    camera.set_cx(0.5f * static_cast<float>(DepthWallScene::kWidth_));
    camera.set_cy(0.5f * static_cast<float>(DepthWallScene::kHeight_));
    const float center = DepthWallScene::kViewSpacing_ *
                         (static_cast<float>(index) - 0.5f * static_cast<float>(count - 1));
    camera.translation_camera_from_world() = Eigen::Vector3f(-center, 0.0f, 0.0f);
    views[index].image().set_width(DepthWallScene::kWidth_);
    views[index].image().set_height(DepthWallScene::kHeight_);
    views[index].image().set_codes(codes);
  }
  return views;
}

inline Eigen::MatrixXf MakeDepthWallPoints() {
  Eigen::MatrixXf points(DepthWallScene::kPointColumns_ * DepthWallScene::kPointRows_, 3);
  for (int row = 0; row < DepthWallScene::kPointRows_; ++row) {
    for (int column = 0; column < DepthWallScene::kPointColumns_; ++column) {
      points.row(row * DepthWallScene::kPointColumns_ + column) =
          Eigen::RowVector3f(DepthWallScene::kPointSpacing_ *
                                 (static_cast<float>(column) -
                                  0.5f * static_cast<float>(DepthWallScene::kPointColumns_ - 1)),
                             DepthWallScene::kPointSpacing_ *
                                 (static_cast<float>(row) -
                                  0.5f * static_cast<float>(DepthWallScene::kPointRows_ - 1)),
                             DepthWallScene::kWallDepth_);
    }
  }
  return points;
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_DEPTH_WALL_SCENE_H_
