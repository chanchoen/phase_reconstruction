#include "core/module/reconstruction/view_loading/optimization_view_loader_with_sparse_model.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"
#include "wrapped_external/tbb_include.h"

#include "core/cache/view_image_cache.h"
#include "core/geometry/image/image_downsample_calculator_with_area_average.h"
#include "core/geometry/image/lens_undistortion_calculator_with_newton.h"
#include "core/geometry/image/pinhole_camera_resolution_converter.h"
#include "core/io/image/image_reader.h"
#include "core/io/image/image_writer.h"
#include "core/io/pose_model/pose_model_reader.h"
#include "core/module/reconstruction/view_loading/view_loading_test_support.h"
#include "core/ports/common/progress_reporter.h"
#include "domain/frame/distorted_camera.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/sparse_model.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/recording_progress_reporter.h"
#include "test_support/stored_image_test_support.h"

namespace phase::core::module {

using ::phase::test_support::RecordingProgressReporter;

struct OrbitPhotograph {
  static constexpr int kImageWidth_ = 64;
  static constexpr int kImageHeight_ = 48;
  static constexpr float kFocalLength_ = 56.0f;
};

static domain::splat::RenderSettings MakeRenderSettings(
    const domain::frame::PinholeCamera& camera) {
  domain::splat::RenderSettings settings;
  settings.set_image_width(camera.width());
  settings.set_image_height(camera.height());
  return settings;
}

static domain::splat::GaussianSet MakeScene() {
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 0.0f), 0.25f, 0.9f,
                               Eigen::Vector3f(0.9f, 0.3f, 0.2f));
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.4f, -0.3f, 0.2f), 0.15f, 0.8f,
                               Eigen::Vector3f(0.1f, 0.8f, 0.4f));
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(-0.3f, 0.35f, -0.1f), 0.2f, 0.7f,
                               Eigen::Vector3f(0.2f, 0.3f, 0.9f));
  return gaussians;
}

struct PhotographedScene {
  std::vector<domain::frame::PinholeCamera> cameras;
  std::vector<domain::frame::RenderedImage> renders;
  std::vector<domain::frame::RgbImage> photographs;
};

static PhotographedScene Photograph(const std::filesystem::path& images_directory,
                                    const std::vector<std::string>& names) {
  const domain::splat::GaussianSet gaussians = MakeScene();
  PhotographedScene scene;
  for (std::size_t index = 0; index < names.size(); ++index) {
    const domain::frame::PinholeCamera camera = test_support::MakeOrbitCamera(
        OrbitPhotograph::kImageWidth_, OrbitPhotograph::kImageHeight_,
        OrbitPhotograph::kFocalLength_, 0.7f * static_cast<float>(index), 3.0f);
    scene.cameras.push_back(camera);
    scene.renders.push_back(*geometry::SplatForwardRasterizerWithSorting::Run(
        gaussians, camera, MakeRenderSettings(camera)));
    scene.photographs.push_back(test_support::QuantizeImage(scene.renders.back()));
    const std::filesystem::path path = images_directory / names[index];
    std::filesystem::create_directories(path.parent_path());
    EXPECT_TRUE(io::ImageWriter::Run(scene.photographs.back(), path));
  }
  return scene;
}

static OptimizationViewLoadingOptions FromFolder(const std::filesystem::path& images,
                                                 OptimizationViewLoadingOptions options = {}) {
  if (options.view_image_cache() == nullptr) {
    options.set_view_image_cache(std::make_shared<cache::ViewImageCache>());
  }
  options.set_stored_images(
      ::phase::test_support::StoreImageFolder(images, *options.view_image_cache()));
  return options;
}

static std::shared_ptr<const domain::frame::RgbImage> CodesOf(
    const domain::frame::OptimizationView& view, const OptimizationViewLoadingOptions& options) {
  return options.view_image_cache()->ReadCodes(view.image());
}

static std::shared_ptr<domain::frame::SparseModel> WriteAndReadModel(
    const test_support::PoseModelTextWriter& writer, const std::filesystem::path& directory) {
  writer.Write(directory);
  std::shared_ptr<domain::frame::SparseModel> model = io::PoseModelReader::Run(directory);
  EXPECT_NE(model, nullptr);
  return model;
}

TEST(OptimizationViewLoaderWithSparseModel, LoadsRegisteredImagesAsPosedTargets) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path images = directory.path() / "images";
  const std::vector<std::string> names = {"a.png", "b.png", "nested/c.png"};
  const PhotographedScene scene = Photograph(images, names);
  test_support::PoseModelTextWriter writer;
  writer.AddPinholeCamera(1, scene.cameras[0]);
  for (std::size_t index = 0; index < names.size(); ++index) {
    writer.AddImage(static_cast<std::uint32_t>(index + 1), 1, names[index], scene.cameras[index]);
  }
  writer.AddPoint(1, Eigen::Vector3f::Zero(), Eigen::Vector3f::Constant(0.5f));
  const std::shared_ptr<domain::frame::SparseModel> model =
      WriteAndReadModel(writer, directory.path() / "m");
  ASSERT_NE(model, nullptr);

  OptimizationViewLoadingOptions options;
  options.set_max_long_side(0);
  options = FromFolder(images, options);
  const ViewLoadingResult result = OptimizationViewLoaderWithSparseModel::Run(*model, options);
  ASSERT_EQ(result.views().size(), 3u);
  EXPECT_EQ(result.image_names(), names);
  EXPECT_TRUE(result.skipped_images().empty());
  for (std::size_t index = 0; index < names.size(); ++index) {
    SCOPED_TRACE(names[index]);
    const domain::frame::OptimizationView& view = result.views()[index];
    const domain::frame::PinholeCamera& truth = scene.cameras[index];
    EXPECT_EQ(view.camera().width(), OrbitPhotograph::kImageWidth_);
    EXPECT_EQ(view.camera().height(), OrbitPhotograph::kImageHeight_);
    EXPECT_FLOAT_EQ(view.camera().fx(), truth.fx());
    EXPECT_FLOAT_EQ(view.camera().cy(), truth.cy());
    EXPECT_TRUE(view.camera().rotation_camera_from_world().isApprox(
        truth.rotation_camera_from_world(), 1e-6f));
    EXPECT_TRUE(view.camera().translation_camera_from_world().isApprox(
        truth.translation_camera_from_world(), 1e-6f));
    ASSERT_NE(view.image().source(), nullptr) << "the view is adopted into the store";
    EXPECT_EQ(CodesOf(view, options)->pixels().size(), static_cast<std::size_t>(64 * 48 * 3));
    const domain::frame::RenderedImage target =
        *test_support::TargetOf(view, options.view_image_cache().get());
    const domain::frame::RgbImage& photograph = scene.photographs[index];
    EXPECT_EQ(target.red()(7, 11),
              static_cast<float>(photograph.pixels()[(7 * 64 + 11) * 3]) / 255.0f);
    EXPECT_EQ(target.blue()(30, 40),
              static_cast<float>(photograph.pixels()[(30 * 64 + 40) * 3 + 2]) / 255.0f);
    EXPECT_EQ(target.alpha().size(), 0);
    const domain::frame::RenderedImage rendered = *geometry::SplatForwardRasterizerWithSorting::Run(
        MakeScene(), view.camera(), MakeRenderSettings(view.camera()));
    EXPECT_LE((rendered.red() - target.red()).cwiseAbs().maxCoeff(), 0.5f / 255.0f + 1e-4f);
    EXPECT_LE((rendered.green() - target.green()).cwiseAbs().maxCoeff(), 0.5f / 255.0f + 1e-4f);
    EXPECT_LE((rendered.blue() - target.blue()).cwiseAbs().maxCoeff(), 0.5f / 255.0f + 1e-4f);
  }
}

TEST(OptimizationViewLoaderWithSparseModel, DownscalesTargetsAndIntrinsicsTogether) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path images = directory.path() / "images";
  const PhotographedScene scene = Photograph(images, {"a.png", "b.png"});
  test_support::PoseModelTextWriter writer;
  writer.AddPinholeCamera(1, scene.cameras[0]);
  writer.AddImage(1, 1, "a.png", scene.cameras[0]);
  writer.AddImage(2, 1, "b.png", scene.cameras[1]);
  writer.AddPoint(1, Eigen::Vector3f::Zero(), Eigen::Vector3f::Constant(0.5f));
  const std::shared_ptr<domain::frame::SparseModel> model =
      WriteAndReadModel(writer, directory.path() / "m");
  ASSERT_NE(model, nullptr);

  for (const auto& long_side : {32, 40}) {
    SCOPED_TRACE(long_side);
    OptimizationViewLoadingOptions options;
    options.set_max_long_side(long_side);
    options = FromFolder(images, options);
    const ViewLoadingResult result = OptimizationViewLoaderWithSparseModel::Run(*model, options);
    ASSERT_EQ(result.views().size(), 2u);
    const double scale = static_cast<double>(long_side) / OrbitPhotograph::kImageWidth_;
    for (std::size_t index = 0; index < 2; ++index) {
      const domain::frame::OptimizationView& view = result.views()[index];
      EXPECT_EQ(view.camera().width(), long_side);
      EXPECT_EQ(view.camera().height(), long_side * 3 / 4);
      EXPECT_FLOAT_EQ(view.camera().fx(),
                      static_cast<float>(OrbitPhotograph::kFocalLength_ * scale));
      EXPECT_FLOAT_EQ(view.camera().cx(),
                      static_cast<float>(0.5 * OrbitPhotograph::kImageWidth_ * scale));
      EXPECT_FLOAT_EQ(view.camera().cy(),
                      static_cast<float>(0.5 * OrbitPhotograph::kImageHeight_ * scale));
      const domain::frame::RenderedImage target =
          *test_support::TargetOf(view, options.view_image_cache().get());
      ASSERT_EQ(target.red().rows(), view.camera().height());
      ASSERT_EQ(target.red().cols(), view.camera().width());
      const std::vector<std::uint8_t>& photograph_pixels = scene.photographs[index].pixels();
      Eigen::MatrixXf full_red(OrbitPhotograph::kImageHeight_, OrbitPhotograph::kImageWidth_);
      for (int y = 0; y < OrbitPhotograph::kImageHeight_; ++y) {
        for (int x = 0; x < OrbitPhotograph::kImageWidth_; ++x) {
          full_red(y, x) =
              static_cast<float>(photograph_pixels[(y * OrbitPhotograph::kImageWidth_ + x) * 3]) /
              255.0f;
        }
      }
      EXPECT_LE((target.red() -
                 *geometry::ImageDownsampleCalculatorWithAreaAverage::Run(full_red, long_side))
                    .cwiseAbs()
                    .maxCoeff(),
                0.5f / 255.0f + 1e-5f);
      const domain::frame::RenderedImage rendered =
          *geometry::SplatForwardRasterizerWithSorting::Run(MakeScene(), view.camera(),
                                                            MakeRenderSettings(view.camera()));
      const double mean_error = (rendered.red() - target.red()).cwiseAbs().mean();
      RecordProperty("mean_abs_error_" + std::to_string(long_side), std::to_string(mean_error));
      EXPECT_LT(mean_error, 0.005);
    }
  }
}

TEST(OptimizationViewLoaderWithSparseModel, ReportsSkippedImagesInModelOrder) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path images = directory.path() / "images";
  const PhotographedScene scene = Photograph(images, {"good.png"});
  std::ofstream(images / "garbage.png") << "this is not an image";
  domain::frame::RgbImage small;
  small.set_width(10);
  small.set_height(8);
  small.pixels().assign(10 * 8 * 3, 128);
  ASSERT_TRUE(io::ImageWriter::Run(small, images / "small.png"));
  ASSERT_TRUE(io::ImageWriter::Run(scene.photographs[0], images / "distorted.png"));
  ASSERT_TRUE(io::ImageWriter::Run(scene.photographs[0], directory.path() / "outside.png"));

  test_support::PoseModelTextWriter writer;
  writer.AddPinholeCamera(1, scene.cameras[0]);
  writer.AddCamera(2, "SIMPLE_RADIAL", OrbitPhotograph::kImageWidth_,
                   OrbitPhotograph::kImageHeight_,
                   {OrbitPhotograph::kFocalLength_, 32.0, 24.0, 0.15});
  const domain::frame::PinholeCamera& pose = scene.cameras[0];
  writer.AddImage(1, 1, "missing.png", pose);
  writer.AddImage(2, 1, "good.png", pose);
  writer.AddImage(3, 1, "garbage.png", pose);
  writer.AddImage(4, 1, "small.png", pose);
  writer.AddImage(5, 2, "distorted.png", pose);
  writer.AddImage(6, 1, "../outside.png", pose);
  writer.AddPoint(1, Eigen::Vector3f::Zero(), Eigen::Vector3f::Constant(0.5f));
  const std::shared_ptr<domain::frame::SparseModel> model =
      WriteAndReadModel(writer, directory.path() / "m");
  ASSERT_NE(model, nullptr);

  OptimizationViewLoadingOptions options;
  options.set_undistort(UndistortionMode::kOff);
  options = FromFolder(images, options);
  const ViewLoadingResult result = OptimizationViewLoaderWithSparseModel::Run(*model, options);
  ASSERT_EQ(result.views().size(), 1u);
  EXPECT_EQ(result.image_names(), std::vector<std::string>{"good.png"});
  const std::vector<std::string> expected_names = {"missing.png", "garbage.png", "small.png",
                                                   "distorted.png", "../outside.png"};
  const std::vector<ViewImageSkipReason> expected_reasons = {
      ViewImageSkipReason::kMissingFile, ViewImageSkipReason::kMissingFile,
      ViewImageSkipReason::kSizeMismatch, ViewImageSkipReason::kDistortedCamera,
      ViewImageSkipReason::kInvalidName};
  ASSERT_EQ(result.skipped_images().size(), expected_names.size());
  for (std::size_t index = 0; index < expected_names.size(); ++index) {
    EXPECT_EQ(result.skipped_images()[index].name(), expected_names[index]);
    EXPECT_EQ(result.skipped_images()[index].reason(), expected_reasons[index]) << index;
  }
  EXPECT_EQ(result.views()[0].camera().width(), OrbitPhotograph::kImageWidth_);
}

TEST(OptimizationViewLoaderWithSparseModel, RejectsNegativeSizesAndLoadsAnEmptyModel) {
  domain::frame::SparseModel model;
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(-1);
  EXPECT_EQ(OptimizationViewLoaderWithSparseModel::Run(model, options).image_loading().failure(),
            OptimizationViewLoadingFailure::kNegativeMaxLongSide);
  const ViewLoadingResult empty =
      OptimizationViewLoaderWithSparseModel::Run(model, OptimizationViewLoadingOptions());
  EXPECT_EQ(empty.image_loading().failure(), OptimizationViewLoadingFailure::kNone);
  EXPECT_FALSE(empty.trajectory().has_value());
  EXPECT_TRUE(empty.views().empty());
  EXPECT_TRUE(empty.skipped_images().empty());
}

struct PhotographedModel {
  test_support::ScopedTempDirectory directory;
  std::filesystem::path images;
  PhotographedScene scene;
  std::shared_ptr<domain::frame::SparseModel> model;
};

static std::unique_ptr<PhotographedModel> MakePhotographedModel(int count) {
  std::unique_ptr<PhotographedModel> made = std::make_unique<PhotographedModel>();
  made->images = made->directory.path() / "images";
  std::vector<std::string> names;
  for (int index = 0; index < count; ++index) {
    names.push_back("view_" + std::to_string(index) + ".png");
  }
  made->scene = Photograph(made->images, names);
  test_support::PoseModelTextWriter writer;
  writer.AddPinholeCamera(1, made->scene.cameras[0]);
  for (int index = 0; index < count; ++index) {
    writer.AddImage(static_cast<std::uint32_t>(index + 1), 1,
                    names[static_cast<std::size_t>(index)],
                    made->scene.cameras[static_cast<std::size_t>(index)]);
  }
  writer.AddPoint(1, Eigen::Vector3f::Zero(), Eigen::Vector3f::Constant(0.5f));
  made->model = WriteAndReadModel(writer, made->directory.path() / "m");
  return made;
}

TEST(OptimizationViewLoaderWithSparseModel, ParallelDecodeGivesTheSameViewsOnEveryRun) {
  const std::unique_ptr<PhotographedModel> made = MakePhotographedModel(7);
  ASSERT_NE(made->model, nullptr);
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(40);
  options = FromFolder(made->images, options);
  const std::shared_ptr<RecordingProgressReporter> progress =
      std::make_shared<RecordingProgressReporter>();
  const ViewLoadingResult first = OptimizationViewLoaderWithSparseModel::Run(*made->model, options);
  const ViewLoadingResult second =
      OptimizationViewLoaderWithSparseModel::Run(*made->model, options, progress);
  ASSERT_EQ(first.views().size(), 7u);
  ASSERT_EQ(second.views().size(), 7u);
  EXPECT_EQ(first.image_names(), second.image_names());
  for (std::size_t index = 0; index < first.views().size(); ++index) {
    EXPECT_EQ(CodesOf(first.views()[index], options)->pixels(),
              CodesOf(second.views()[index], options)->pixels());
    EXPECT_EQ(first.views()[index].camera().fx(), second.views()[index].camera().fx());
  }
  const std::vector<float> fractions = progress->fractions();
  const std::vector<std::thread::id> threads = progress->threads();
  ASSERT_FALSE(fractions.empty());
  EXPECT_FLOAT_EQ(fractions.back(), 1.0f);
  for (std::size_t index = 0; index < fractions.size(); ++index) {
    EXPECT_EQ(threads[index], std::this_thread::get_id());
    if (index > 0) {
      EXPECT_GT(fractions[index], fractions[index - 1]);
    }
  }
}

TEST(OptimizationViewLoaderWithSparseModel, AStopBeforeLoadingGivesNoViewsAndNoSkips) {
  const std::unique_ptr<PhotographedModel> made = MakePhotographedModel(4);
  ASSERT_NE(made->model, nullptr);
  std::stop_source stop_source;
  stop_source.request_stop();
  const std::shared_ptr<RecordingProgressReporter> progress =
      std::make_shared<RecordingProgressReporter>();
  const ViewLoadingResult result = OptimizationViewLoaderWithSparseModel::Run(
      *made->model, FromFolder(made->images), progress, stop_source.get_token());
  EXPECT_EQ(result.image_loading().failure(), OptimizationViewLoadingFailure::kNone);
  EXPECT_TRUE(result.views().empty());
  EXPECT_TRUE(result.image_names().empty());
  EXPECT_TRUE(result.skipped_images().empty());
  EXPECT_FALSE(result.trajectory().has_value());
  ASSERT_FALSE(progress->fractions().empty());
  EXPECT_FLOAT_EQ(progress->fractions().back(), 1.0f);
}

TEST(OptimizationViewLoaderWithSparseModel, AStopDuringLoadingKeepsOnlyCompleteViews) {
  const std::unique_ptr<PhotographedModel> made = MakePhotographedModel(5);
  ASSERT_NE(made->model, nullptr);
  std::stop_source stop_source;
  const std::shared_ptr<test_support::StoppingProgressReporter> progress =
      std::make_shared<test_support::StoppingProgressReporter>(stop_source);
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(0);
  options = FromFolder(made->images, options);
  ViewLoadingResult result;
  tbb::task_arena single_thread(1);
  single_thread.execute([&made, &options, &progress, &stop_source, &result] {
    result = OptimizationViewLoaderWithSparseModel::Run(*made->model, options, progress,
                                                        stop_source.get_token());
  });
  EXPECT_EQ(result.image_loading().failure(), OptimizationViewLoadingFailure::kNone);
  ASSERT_EQ(result.views().size(), 1u);
  ASSERT_EQ(result.image_names().size(), 1u);
  EXPECT_TRUE(result.skipped_images().empty());
  const std::vector<domain::frame::SparseImage>& images = made->model->images();
  const std::vector<domain::frame::SparseImage>::const_iterator loaded = std::find_if(
      images.begin(), images.end(), [&result](const domain::frame::SparseImage& image) {
        return image.name() == result.image_names()[0];
      });
  ASSERT_NE(loaded, images.end());
  const std::size_t index = static_cast<std::size_t>(loaded - images.begin());
  ASSERT_NE(CodesOf(result.views()[0], options), nullptr);
  EXPECT_EQ(CodesOf(result.views()[0], options)->pixels(), made->scene.photographs[index].pixels());
  EXPECT_FLOAT_EQ(result.views()[0].camera().fx(), made->scene.cameras[index].fx());
  ASSERT_FALSE(progress->fractions().empty());
  EXPECT_FLOAT_EQ(progress->fractions().back(), 1.0f);
}

TEST(OptimizationViewLoaderWithSparseModel, StoredViewsOverTheBudgetAreSpilledAndReadBack) {
  const std::unique_ptr<PhotographedModel> made = MakePhotographedModel(5);
  ASSERT_NE(made->model, nullptr);
  const std::size_t view_bytes = 48u * 36u * 3u;
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(48);
  options.set_view_image_cache(std::make_shared<cache::ViewImageCache>(2 * view_bytes));
  options = FromFolder(made->images, options);
  const ViewLoadingResult stored =
      OptimizationViewLoaderWithSparseModel::Run(*made->model, options);
  ASSERT_EQ(stored.views().size(), 5u);
  std::filesystem::remove_all(made->images);
  for (std::size_t index = 0; index < stored.views().size(); ++index) {
    const domain::frame::OptimizationView& view = stored.views()[index];
    EXPECT_EQ(view.image().codes(), nullptr);
    EXPECT_TRUE(view.image().HasSize(48, 36));
    const std::optional<domain::frame::RenderedImage> target =
        test_support::TargetOf(view, options.view_image_cache().get());
    ASSERT_TRUE(target.has_value()) << "read from memory or the spill, never the photograph";
    EXPECT_EQ(target->red().cols(), 48);
  }
}

struct FisheyePhotograph {
  static constexpr int kWidth_ = 64;
  static constexpr int kHeight_ = 48;
};

static domain::frame::SparseCamera FisheyeCamera(double cx) {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(1);
  camera.set_model(domain::frame::SparseCameraModel::kOpencvFisheye);
  camera.set_width(FisheyePhotograph::kWidth_);
  camera.set_height(FisheyePhotograph::kHeight_);
  camera.set_params({22.0, 22.5, cx, 23.7, 0.05, 0.01, 0.0, 0.0});
  return camera;
}

static domain::frame::LensDistortion FisheyeDistortion() {
  domain::frame::LensDistortion distortion;
  distortion.set_model(domain::frame::LensDistortionModel::kEquidistantFisheye);
  distortion.set_k1(0.05);
  distortion.set_k2(0.01);
  return distortion;
}

static double SceneBrightness(double x, double y) {
  return 0.5 + 0.35 * std::sin(2.0 * x) * std::cos(1.5 * y);
}

static domain::frame::SparseModel FisheyeModel(double cx = 32.3) {
  domain::frame::SparseModel model;
  model.cameras().emplace(1, FisheyeCamera(cx));
  domain::frame::SparseImage image;
  image.set_image_id(1);
  image.set_camera_id(1);
  image.set_name("fish.png");
  image.set_quaternion_camera_from_world(Eigen::Vector4d(0.9, 0.1, -0.3, 0.2));
  image.set_translation_camera_from_world(Eigen::Vector3d(0.5, -0.25, 2.0));
  model.images().push_back(image);
  return model;
}

static void WriteFisheyePhotograph(const std::filesystem::path& path, double offset = 0.0) {
  const domain::frame::SparseCamera camera = FisheyeCamera(32.3);
  const std::vector<double>& params = camera.params();
  domain::frame::RgbImage image;
  image.set_width(FisheyePhotograph::kWidth_);
  image.set_height(FisheyePhotograph::kHeight_);
  std::vector<std::uint8_t>& pixels = image.pixels();
  for (int row = 0; row < FisheyePhotograph::kHeight_; ++row) {
    for (int column = 0; column < FisheyePhotograph::kWidth_; ++column) {
      const Eigen::Vector2d distorted((column + 0.5 - params[2]) / params[0],
                                      (row + 0.5 - params[3]) / params[1]);
      const std::optional<Eigen::Vector2d> ray =
          geometry::LensUndistortionCalculatorWithNewton::Run(FisheyeDistortion(), distorted);
      const double value = ray.has_value() ? SceneBrightness(ray->x(), ray->y()) + offset : 0.0;
      const std::uint8_t code =
          static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0, 1.0) * 255.0));
      pixels.insert(pixels.end(), {code, code, code});
    }
  }
  ASSERT_TRUE(io::ImageWriter::Run(image, path));
}

TEST(OptimizationViewLoaderWithSparseModel, AutoResamplesAFisheyeToItsPinholeCamera) {
  const test_support::ScopedTempDirectory directory;
  WriteFisheyePhotograph(directory.path() / "fish.png");
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(0);
  options = FromFolder(directory.path(), options);
  const ViewLoadingResult result =
      OptimizationViewLoaderWithSparseModel::Run(FisheyeModel(), options);
  ASSERT_EQ(result.views().size(), 1u);
  EXPECT_TRUE(result.skipped_images().empty());
  EXPECT_EQ(result.image_loading().undistorted_view_count(), 1u);
  EXPECT_EQ(result.image_loading().cached_view_count(), 0u);
  ASSERT_EQ(result.image_loading().undistorted_cameras().size(), 1u);
  EXPECT_EQ(result.image_loading().undistorted_cameras()[0].camera_id(), 1u);
  EXPECT_DOUBLE_EQ(result.image_loading().undistorted_cameras()[0].intrinsics().focal_scale(),
                   0.75);

  const domain::frame::OptimizationView& view = result.views()[0];
  EXPECT_EQ(view.camera().width(), FisheyePhotograph::kWidth_);
  EXPECT_EQ(view.camera().height(), FisheyePhotograph::kHeight_);
  EXPECT_NEAR(view.camera().fx(), 0.75 * 22.0, 1e-4);
  EXPECT_NEAR(view.camera().fy(), 0.75 * 22.5, 1e-4);
  EXPECT_FLOAT_EQ(view.camera().cx(), 32.3f);
  const Eigen::Quaternionf rotation = Eigen::Quaternionf(0.9f, 0.1f, -0.3f, 0.2f).normalized();
  EXPECT_TRUE(
      view.camera().rotation_camera_from_world().isApprox(rotation.toRotationMatrix(), 1e-5f));
  EXPECT_FLOAT_EQ(view.camera().translation_camera_from_world().z(), 2.0f);

  const domain::frame::RenderedImage target =
      *test_support::TargetOf(view, options.view_image_cache().get());
  double total_error = 0.0;
  double worst_error = 0.0;
  for (int row = 0; row < FisheyePhotograph::kHeight_; ++row) {
    for (int column = 0; column < FisheyePhotograph::kWidth_; ++column) {
      const double x = (column + 0.5 - view.camera().cx()) / view.camera().fx();
      const double y = (row + 0.5 - view.camera().cy()) / view.camera().fy();
      const double error = std::abs(target.red()(row, column) - SceneBrightness(x, y));
      total_error += error;
      worst_error = std::max(worst_error, error);
      EXPECT_EQ(target.red()(row, column), target.blue()(row, column));
    }
  }
  EXPECT_LT(total_error / (FisheyePhotograph::kWidth_ * FisheyePhotograph::kHeight_), 0.006);
  EXPECT_LT(worst_error, 0.03);
}

TEST(OptimizationViewLoaderWithSparseModel, OffSkipsDistortedCamerasWithTheReason) {
  const test_support::ScopedTempDirectory directory;
  WriteFisheyePhotograph(directory.path() / "fish.png");
  OptimizationViewLoadingOptions options;
  options.set_undistort(UndistortionMode::kOff);
  const ViewLoadingResult result = OptimizationViewLoaderWithSparseModel::Run(
      FisheyeModel(), FromFolder(directory.path(), options));
  EXPECT_TRUE(result.views().empty());
  ASSERT_EQ(result.skipped_images().size(), 1u);
  EXPECT_EQ(result.skipped_images()[0].reason(), ViewImageSkipReason::kDistortedCamera);
  EXPECT_EQ(result.skipped_images()[0].camera_id(), 1u);
  EXPECT_EQ(result.image_loading().undistorted_view_count(), 0u);
}

TEST(OptimizationViewLoaderWithSparseModel, ALensThatCannotBeUndistortedIsReported) {
  const test_support::ScopedTempDirectory directory;
  WriteFisheyePhotograph(directory.path() / "fish.png");
  const ViewLoadingResult result =
      OptimizationViewLoaderWithSparseModel::Run(FisheyeModel(-5.0), FromFolder(directory.path()));
  EXPECT_TRUE(result.views().empty());
  ASSERT_EQ(result.skipped_images().size(), 1u);
  EXPECT_EQ(result.skipped_images()[0].reason(), ViewImageSkipReason::kUndistortionFailed);
  EXPECT_TRUE(result.image_loading().undistorted_cameras().empty());
}

TEST(OptimizationViewLoaderWithSparseModel, DownscalingKeepsTheCameraConsistentWithTheTarget) {
  const test_support::ScopedTempDirectory directory;
  WriteFisheyePhotograph(directory.path() / "fish.png");
  OptimizationViewLoadingOptions full;
  full.set_max_long_side(0);
  full = FromFolder(directory.path(), full);
  OptimizationViewLoadingOptions half;
  half.set_max_long_side(32);
  half = FromFolder(directory.path(), half);
  const ViewLoadingResult full_result =
      OptimizationViewLoaderWithSparseModel::Run(FisheyeModel(), full);
  const ViewLoadingResult half_result =
      OptimizationViewLoaderWithSparseModel::Run(FisheyeModel(), half);
  ASSERT_EQ(half_result.views().size(), 1u);
  const domain::frame::OptimizationView& view = half_result.views()[0];
  const domain::frame::RenderedImage target =
      *test_support::TargetOf(view, half.view_image_cache().get());
  EXPECT_EQ(target.red().cols(), 32);
  EXPECT_EQ(target.red().rows(), 24);
  const domain::frame::PinholeCamera expected =
      geometry::PinholeCameraResolutionConverter::Run(full_result.views()[0].camera(), 32, 24)
          .value();
  EXPECT_FLOAT_EQ(view.camera().fx(), expected.fx());
  EXPECT_FLOAT_EQ(view.camera().cy(), expected.cy());
  EXPECT_EQ(view.camera().width(), 32);
}

TEST(OptimizationViewLoaderWithSparseModel,
     AStoredPhotoGivesAnUndistortedViewWithoutTheFileOrAnyCacheFile) {
  const test_support::ScopedTempDirectory directory;
  const std::filesystem::path photograph = directory.path() / "images" / "fish.png";
  std::filesystem::create_directories(photograph.parent_path());
  WriteFisheyePhotograph(photograph);
  OptimizationViewLoadingOptions options;
  options.set_max_long_side(0);
  options = FromFolder(photograph.parent_path(), options);
  std::filesystem::remove_all(photograph.parent_path());

  const ViewLoadingResult stored =
      OptimizationViewLoaderWithSparseModel::Run(FisheyeModel(), options);
  ASSERT_EQ(stored.views().size(), 1u);
  EXPECT_EQ(stored.image_loading().undistorted_view_count(), 1u);
  ASSERT_NE(stored.views()[0].image().source(), nullptr);
  EXPECT_EQ(stored.views()[0].image().source()->kind(),
            domain::frame::ViewImageSourceKind::kStoredImage);
  const std::shared_ptr<const domain::frame::RgbImage> stored_codes =
      CodesOf(stored.views()[0], options);
  ASSERT_NE(stored_codes, nullptr);
  EXPECT_EQ(stored_codes->width(), FisheyePhotograph::kWidth_);
  EXPECT_EQ(std::distance(std::filesystem::directory_iterator(directory.path()),
                          std::filesystem::directory_iterator()),
            0)
      << "no cache file is written";
}

}  // namespace phase::core::module
