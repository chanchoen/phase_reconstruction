#ifndef TEST_UNIT_CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_TEST_SUPPORT_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/cache/view_image_cache.h"
#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "core/geometry/image/undistorted_view_key_calculator.h"
#include "core/geometry/image/undistortion_map_generator.h"
#include "core/io/image/image_writer.h"
#include "core/io/pose_model/distorted_camera_converter.h"
#include "core/io/pose_model/pinhole_camera_converter.h"
#include "core/module/reconstruction/view_loading/view_image_loading_state.h"
#include "domain/frame/distorted_camera.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/sparse_model.h"
#include "domain/frame/view_image_source.h"
#include "view_loading_test_support.h"

namespace phase::core::module::test_support {

struct ViewImageFixture {
  static constexpr int kWidth_ = 64;
  static constexpr int kHeight_ = 48;
  static constexpr double kFocalLength_ = 56.0;
  static constexpr double kFisheyePrincipalX_ = 32.3;
  static constexpr double kUnusableFisheyePrincipalX_ = -5.0;
  static constexpr int kShadePeriod_ = 11;
};

inline domain::frame::RgbImage MakeShadedImage(int width, int height, std::uint8_t shade) {
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  std::vector<std::uint8_t>& pixels = image.pixels();
  pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) *
                domain::frame::RgbImage::kChannelCount_);
  for (std::size_t index = 0; index < pixels.size(); ++index) {
    pixels[index] = static_cast<std::uint8_t>(shade + index % ViewImageFixture::kShadePeriod_);
  }
  return image;
}

inline bool WriteShadedImage(const std::filesystem::path& path, std::uint8_t shade,
                             int width = ViewImageFixture::kWidth_,
                             int height = ViewImageFixture::kHeight_) {
  std::filesystem::create_directories(path.parent_path());
  return io::ImageWriter::Run(MakeShadedImage(width, height, shade), path);
}

inline domain::frame::SparseCamera MakePinholeSparseCamera(std::uint32_t camera_id) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(camera_id);
  camera.set_model(domain::frame::SparseCameraModel::kPinhole);
  camera.set_width(ViewImageFixture::kWidth_);
  camera.set_height(ViewImageFixture::kHeight_);
  camera.set_params({ViewImageFixture::kFocalLength_, ViewImageFixture::kFocalLength_,
                     0.5 * ViewImageFixture::kWidth_, 0.5 * ViewImageFixture::kHeight_});
  return camera;
}

inline domain::frame::SparseCamera MakeFisheyeSparseCamera(
    std::uint32_t camera_id, double cx = ViewImageFixture::kFisheyePrincipalX_) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(camera_id);
  camera.set_model(domain::frame::SparseCameraModel::kOpencvFisheye);
  camera.set_width(ViewImageFixture::kWidth_);
  camera.set_height(ViewImageFixture::kHeight_);
  camera.set_params({22.0, 22.5, cx, 23.7, 0.05, 0.01, 0.0, 0.0});
  return camera;
}

inline domain::frame::SparseImage MakeSparseImage(std::uint32_t image_id, std::uint32_t camera_id,
                                                  const std::string& name) {
  domain::frame::SparseImage image;
  image.set_image_id(image_id);
  image.set_camera_id(camera_id);
  image.set_name(name);
  image.set_translation_camera_from_world(Eigen::Vector3d(0.25, -0.5, 2.0));
  return image;
}

inline std::shared_ptr<const domain::frame::ViewImageSource> StoreShadedImage(
    cache::ViewImageCache& cache, std::uint8_t shade, int width = ViewImageFixture::kWidth_,
    int height = ViewImageFixture::kHeight_) {
  domain::frame::ViewImageSource description;
  description.set_decoded_width(width);
  description.set_decoded_height(height);
  return cache.Adopt(
      std::make_shared<const domain::frame::RgbImage>(MakeShadedImage(width, height, shade)),
      description);
}

inline ViewImagePlan MakePinholePlan(const domain::frame::SparseCamera& sparse_camera,
                                     const domain::frame::SparseImage& image,
                                     std::shared_ptr<const domain::frame::ViewImageSource> source) {
  ViewImagePlan plan;
  plan.set_image(&image);
  plan.set_sparse_camera(&sparse_camera);
  plan.camera() = *io::PinholeCameraConverter::Run(sparse_camera, image);
  plan.set_stored_source(std::move(source));
  return plan;
}

inline std::optional<CameraUndistortion> MakeCameraUndistortion(
    const domain::frame::SparseCamera& sparse_camera, const domain::frame::SparseImage& image,
    int max_long_side) {
  const std::optional<domain::frame::DistortedCamera> distorted =
      io::DistortedCameraConverter::Run(sparse_camera, image);
  if (!distorted.has_value()) {
    return std::nullopt;
  }
  const std::optional<geometry::UndistortedPinholeIntrinsics> intrinsics =
      geometry::UndistortedPinholeIntrinsicsCalculator::Run(*distorted);
  if (!intrinsics.has_value()) {
    return std::nullopt;
  }
  CameraUndistortion undistortion;
  undistortion.intrinsics() = *intrinsics;
  undistortion.set_map(geometry::UndistortionMapGenerator::Run(*distorted, intrinsics->camera()));
  undistortion.set_key(
      geometry::UndistortedViewKeyCalculator::Run(sparse_camera, *intrinsics, max_long_side));
  return undistortion;
}

inline ViewImagePlan MakeUndistortedPlan(
    const domain::frame::SparseCamera& sparse_camera, const domain::frame::SparseImage& image,
    const CameraUndistortion& undistortion,
    std::shared_ptr<const domain::frame::ViewImageSource> source) {
  ViewImagePlan plan;
  plan.set_image(&image);
  plan.set_sparse_camera(&sparse_camera);
  plan.set_undistortion(&undistortion);
  plan.camera() = undistortion.intrinsics().camera();
  plan.set_stored_source(std::move(source));
  return plan;
}

}  // namespace phase::core::module::test_support

#endif  // TEST_UNIT_CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_IMAGE_TEST_SUPPORT_H_
