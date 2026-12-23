#include "core/module/reconstruction/view_loading/optimization_view_loader_with_trajectory.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "wrapped_external/tbb_include.h"

#include "core/cache/view_image_cache.h"
#include "core/io/binary/binary_file_reader.h"
#include "core/io/image/image_writer.h"
#include "core/io/path/relative_path_calculator.h"
#include "core/module/reconstruction/view_loading/view_loading_test_support.h"
#include "domain/frame/rgb_image.h"
#include "test_support/recording_progress_reporter.h"
#include "test_support/stored_image_test_support.h"
#include "test_support/trajectory_test_support.h"

namespace phase::core::module {

using ::phase::test_support::RecordingProgressReporter;

struct TrajectoryFrameImage {
  static constexpr int kWidth_ = 64;
  static constexpr int kHeight_ = 48;
};

using io::test_support::MakePose;
using io::test_support::ScopedTrajectoryDirectory;

static std::filesystem::path WriteFrame(const std::filesystem::path& directory,
                                        const std::string& name, std::uint8_t shade) {
  domain::frame::RgbImage image;
  image.set_width(TrajectoryFrameImage::kWidth_);
  image.set_height(TrajectoryFrameImage::kHeight_);
  std::vector<std::uint8_t>& pixels = image.pixels();
  pixels.resize(
      static_cast<std::size_t>(TrajectoryFrameImage::kWidth_ * TrajectoryFrameImage::kHeight_ * 3));
  for (std::size_t index = 0; index < pixels.size(); ++index) {
    pixels[index] = static_cast<std::uint8_t>(shade + index % 7);
  }
  const std::filesystem::path path = directory / name;
  EXPECT_TRUE(io::ImageWriter::Run(image, path));
  return path;
}

static ViewLoadingResult LoadFrames(const domain::frame::CameraTrajectory& trajectory,
                                    const std::vector<std::filesystem::path>& frames,
                                    const std::filesystem::path& directory,
                                    TrajectoryViewLoadingOptions options,
                                    std::shared_ptr<cache::ViewImageCache> view_image_cache,
                                    std::stop_token stop_token = {}) {
  std::vector<std::string> names;
  ::phase::test_support::StoredImages stored;
  for (const auto& frame : frames) {
    const std::string name =
        io::RelativePathCalculator::Run(frame, directory).value_or(std::string());
    names.push_back(name);
    std::shared_ptr<const domain::frame::ViewImageSource> source =
        ::phase::test_support::StoreImageFile(frame, *view_image_cache);
    if (source != nullptr) {
      stored[name] = std::move(source);
    }
  }
  options.set_stored_images(stored);
  return OptimizationViewLoaderWithTrajectory::Run(trajectory, names, options,
                                                   std::move(view_image_cache), stop_token);
}

static std::shared_ptr<const std::vector<std::uint8_t>> DepthStreamOf(
    const std::filesystem::path& path) {
  std::optional<std::vector<std::uint8_t>> bytes = io::BinaryFileReader::Run(path);
  return bytes.has_value() ? std::make_shared<const std::vector<std::uint8_t>>(std::move(*bytes))
                           : nullptr;
}

static domain::frame::TrajectoryIntrinsics MakeIntrinsics(double fx, double fy, double cx,
                                                          double cy) {
  domain::frame::TrajectoryIntrinsics intrinsics;
  intrinsics.set_fx(fx);
  intrinsics.set_fy(fy);
  intrinsics.set_cx(cx);
  intrinsics.set_cy(cy);
  return intrinsics;
}

static domain::frame::CameraTrajectory NamedTrajectory(int count) {
  domain::frame::CameraTrajectory trajectory;
  trajectory.set_format(domain::frame::TrajectoryFormat::kArkitJson);
  for (int index = 0; index < count; ++index) {
    domain::frame::TrajectorySample sample;
    sample.set_name("frame_00000" + std::to_string(index));
    sample.set_time_s(0.1 * index);
    sample.set_world_from_camera(
        MakePose({0.0, 0.0, 1.0}, 0.1 * index, {static_cast<double>(index), 0.0, 1.0}));
    sample.set_intrinsics(MakeIntrinsics(60.0, 61.0, 32.0, 24.0));
    trajectory.samples().push_back(sample);
  }
  return trajectory;
}

static Eigen::Vector3f ToCamera(const domain::frame::PinholeCamera& camera,
                                const Eigen::Vector3f& world) {
  return camera.rotation_camera_from_world() * world + camera.translation_camera_from_world();
}

static std::string MessageOf(const domain::frame::CameraTrajectory& trajectory,
                             const std::vector<std::filesystem::path>& frames,
                             const std::filesystem::path& directory,
                             const TrajectoryViewLoadingOptions& options) {
  const ViewLoadingResult result =
      LoadFrames(trajectory, frames, directory, options, std::make_shared<cache::ViewImageCache>());
  EXPECT_TRUE(result.trajectory().has_value());
  if (result.trajectory()->failure() == TrajectoryViewLoadingFailure::kNone) {
    return "no error";
  }
  return result.trajectory()->failure_message();
}

TEST(OptimizationViewLoaderWithTrajectory, NamedFramesTakeTheirPosesAndDepthGivesThePoints) {
  const ScopedTrajectoryDirectory directory;
  std::vector<std::filesystem::path> frames;
  for (int index = 0; index < 3; ++index) {
    frames.push_back(WriteFrame(directory.path(), "frame_00000" + std::to_string(index) + ".png",
                                static_cast<std::uint8_t>(40 * index)));
  }
  std::vector<Eigen::MatrixXf> depths;
  for (int index = 0; index < 4; ++index) {
    depths.push_back(Eigen::MatrixXf::Constant(12, 16, 1.0f + 0.5f * static_cast<float>(index)));
  }
  io::test_support::WriteDepthStream(directory.path() / "depth.bin", depths);
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);
  options.set_depth_stream(DepthStreamOf(directory.path() / "depth.bin"));
  options.sampling().set_points_per_view(192);

  const domain::frame::CameraTrajectory trajectory = NamedTrajectory(4);
  const ViewLoadingResult result = LoadFrames(trajectory, frames, directory.path(), options,
                                              std::make_shared<cache::ViewImageCache>());
  ASSERT_EQ(result.views().size(), 3u);
  ASSERT_TRUE(result.trajectory().has_value());
  EXPECT_EQ(result.trajectory()->failure(), TrajectoryViewLoadingFailure::kNone);
  EXPECT_EQ(result.image_loading().failure(), OptimizationViewLoadingFailure::kNone);
  EXPECT_TRUE(result.trajectory()->used_depth());
  EXPECT_EQ(result.image_names(),
            (std::vector<std::string>{"frame_000000.png", "frame_000001.png", "frame_000002.png"}));
  EXPECT_EQ(result.trajectory()->matching().matches().size(), 3u);
  EXPECT_TRUE(result.skipped_images().empty());
  for (int index = 0; index < 3; ++index) {
    const domain::frame::PinholeCamera& camera =
        result.views()[static_cast<std::size_t>(index)].camera();
    EXPECT_EQ(camera.width(), TrajectoryFrameImage::kWidth_);
    EXPECT_FLOAT_EQ(camera.fx(), 60.0f);
    EXPECT_FLOAT_EQ(camera.fy(), 61.0f);
    const Eigen::Matrix4d& pose =
        trajectory.samples()[static_cast<std::size_t>(index)].world_from_camera();
    const Eigen::Matrix3f expected_rotation = pose.topLeftCorner(3, 3).transpose().cast<float>();
    EXPECT_TRUE(camera.rotation_camera_from_world().isApprox(expected_rotation, 1e-6f));
    const Eigen::Vector3f center =
        -camera.rotation_camera_from_world().transpose() * camera.translation_camera_from_world();
    EXPECT_TRUE(center.isApprox(pose.topRightCorner(3, 1).cast<float>(), 1e-5f));
  }
  ASSERT_NE(result.trajectory()->model(), nullptr);
  ASSERT_EQ(result.trajectory()->model()->point_positions().rows(), 3 * 192);
  EXPECT_EQ(result.trajectory()->model()->images().size(), 3u);
  EXPECT_EQ(result.trajectory()->model()->point_errors().minCoeff(), -1.0f);
  const Eigen::Vector3f last =
      result.trajectory()->model()->point_positions().row(3 * 192 - 1).transpose();
  EXPECT_NEAR(ToCamera(result.views()[2].camera(), last).z(), 2.0f, 1e-4f);
}

TEST(OptimizationViewLoaderWithTrajectory, TimestampStemsInterpolateWithGivenIntrinsics) {
  const ScopedTrajectoryDirectory directory;
  const std::vector<std::filesystem::path> frames = {
      WriteFrame(directory.path(), "1305031102.175304.png", 10),
      WriteFrame(directory.path(), "1305031102.225304.png", 20),
      WriteFrame(directory.path(), "1305031109.000000.png", 30)};
  domain::frame::CameraTrajectory trajectory;
  trajectory.set_format(domain::frame::TrajectoryFormat::kTum);
  for (int index = 0; index < 2; ++index) {
    domain::frame::TrajectorySample sample;
    sample.set_time_s(1305031102.175304 + 0.1 * index);
    sample.set_world_from_camera(
        MakePose({0.0, 0.0, 1.0}, 0.0, {static_cast<double>(index), 0.0, 0.0}));
    trajectory.samples().push_back(sample);
  }
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(32);
  options.matching().set_time_tolerance(0.06);
  options.sampling().set_points_per_view(10);
  EXPECT_NE(MessageOf(trajectory, frames, directory.path(), options).find("no camera intrinsics"),
            std::string::npos);

  options.intrinsics() = MakeIntrinsics(60.0, 60.0, 32.0, 24.0);
  const ViewLoadingResult result = LoadFrames(trajectory, frames, directory.path(), options,
                                              std::make_shared<cache::ViewImageCache>());
  ASSERT_EQ(result.views().size(), 2u);
  EXPECT_FALSE(result.trajectory()->used_depth());
  EXPECT_EQ(result.trajectory()->matching().matches()[0].kind(),
            geometry::TrajectoryMatchKind::kExactTime);
  EXPECT_EQ(result.trajectory()->matching().matches()[1].kind(),
            geometry::TrajectoryMatchKind::kInterpolated);
  ASSERT_EQ(result.trajectory()->matching().skips().size(), 1u);
  EXPECT_EQ(result.trajectory()->matching().skips()[0].frame_index(), 2u);
  const domain::frame::PinholeCamera& camera = result.views()[1].camera();
  EXPECT_EQ(camera.width(), 32);
  EXPECT_FLOAT_EQ(camera.fx(), 30.0f);
  EXPECT_NEAR(camera.translation_camera_from_world().x(), -0.5f, 1e-5f);
  EXPECT_EQ(result.trajectory()->model()->point_positions().rows(), 20);
}

TEST(OptimizationViewLoaderWithTrajectory, ACameraOfTheVideosSizeIsScaledToTheStoredFrames) {
  const std::shared_ptr<cache::ViewImageCache> store = std::make_shared<cache::ViewImageCache>();
  domain::frame::ViewImageSource description;
  description.set_decoded_width(TrajectoryFrameImage::kWidth_);
  description.set_decoded_height(TrajectoryFrameImage::kHeight_);
  ::phase::test_support::StoredImages stored;
  const std::vector<std::string> names = {"frame_000000.jpg", "frame_000001.jpg"};
  for (const std::string& name : names) {
    std::shared_ptr<domain::frame::RgbImage> half = std::make_shared<domain::frame::RgbImage>();
    half->set_width(TrajectoryFrameImage::kWidth_ / 2);
    half->set_height(TrajectoryFrameImage::kHeight_ / 2);
    half->pixels().assign(static_cast<std::size_t>(half->width() * half->height() * 3), 90);
    stored[name] = store->Adopt(std::move(half), description);
  }
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);
  options.set_stored_images(stored);
  options.sampling().set_points_per_view(10);
  const ViewLoadingResult result = OptimizationViewLoaderWithTrajectory::Run(
      NamedTrajectory(2), names, options, store, std::stop_token());
  ASSERT_EQ(result.views().size(), 2u) << result.trajectory()->failure_message();
  const domain::frame::PinholeCamera& camera = result.views()[0].camera();
  EXPECT_EQ(camera.width(), TrajectoryFrameImage::kWidth_ / 2);
  EXPECT_FLOAT_EQ(camera.fx(), 30.0f);
  EXPECT_FLOAT_EQ(camera.cx(), 16.0f);
}

TEST(OptimizationViewLoaderWithTrajectory, ExplainsWhyFramesCannotBePosed) {
  const ScopedTrajectoryDirectory directory;
  const std::vector<std::filesystem::path> frames = {
      WriteFrame(directory.path(), "frame_000000.png", 10),
      WriteFrame(directory.path(), "frame_000001.png", 20)};
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);

  domain::frame::CameraTrajectory renamed = NamedTrajectory(2);
  renamed.samples()[0].set_name("other_0");
  renamed.samples()[1].set_name("other_1");
  const std::string no_match = MessageOf(renamed, frames, directory.path(), options);
  EXPECT_NE(no_match.find("None of the 2 frames"), std::string::npos) << no_match;
  EXPECT_NE(no_match.find("'frame_000000'"), std::string::npos) << no_match;
  EXPECT_NE(no_match.find("'other_0'"), std::string::npos) << no_match;

  domain::frame::CameraTrajectory native = NamedTrajectory(2);
  for (auto& sample : native.samples()) {
    sample.set_intrinsics(MakeIntrinsics(1427.0, 1427.0, 956.6, 724.6));
  }
  EXPECT_NE(MessageOf(native, frames, directory.path(), options).find("appear resized"),
            std::string::npos);

  options.set_initial_points(TrajectoryInitialPoints::kDepth);
  EXPECT_NE(
      MessageOf(NamedTrajectory(2), frames, directory.path(), options).find("no depth stream"),
      std::string::npos);
  io::test_support::WriteDepthStream(
      directory.path() / "depth.bin",
      {Eigen::MatrixXf::Constant(3, 4, 1.0f), Eigen::MatrixXf::Constant(3, 4, 1.0f),
       Eigen::MatrixXf::Constant(3, 4, 1.0f)});
  options.set_depth_stream(DepthStreamOf(directory.path() / "depth.bin"));
  EXPECT_NE(MessageOf(NamedTrajectory(2), frames, directory.path(), options).find("one to one"),
            std::string::npos);
  options.set_depth_stream(DepthStreamOf(directory.path() / "missing.bin"));
  EXPECT_NE(
      MessageOf(NamedTrajectory(2), frames, directory.path(), options).find("no depth stream"),
      std::string::npos);

  io::test_support::WriteDepthStream(
      directory.path() / "far.bin",
      {Eigen::MatrixXf::Constant(3, 4, 50.0f), Eigen::MatrixXf::Constant(3, 4, 50.0f)});
  options.set_depth_stream(DepthStreamOf(directory.path() / "far.bin"));
  EXPECT_NE(MessageOf(NamedTrajectory(2), frames, directory.path(), options).find("Max Depth"),
            std::string::npos);

  EXPECT_EQ(LoadFrames(NamedTrajectory(2), {}, directory.path(), options,
                       std::make_shared<cache::ViewImageCache>())
                .trajectory()
                ->failure(),
            TrajectoryViewLoadingFailure::kUnusableInput);
}

static std::string NoMatchMessageOfFrame(const ScopedTrajectoryDirectory& directory,
                                         const std::string& name) {
  domain::frame::CameraTrajectory trajectory;
  trajectory.set_format(domain::frame::TrajectoryFormat::kTum);
  for (int index = 0; index < 2; ++index) {
    domain::frame::TrajectorySample sample;
    sample.set_time_s(1000.0 + 0.1 * index);
    sample.set_world_from_camera(MakePose({0.0, 0.0, 1.0}, 0.0, {0.0, 0.0, 0.0}));
    trajectory.samples().push_back(sample);
  }
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);
  return MessageOf(trajectory, {WriteFrame(directory.path(), name, 10)}, directory.path(), options);
}

TEST(OptimizationViewLoaderWithTrajectory, DecimalFrameStemsAreReadAsSeconds) {
  const ScopedTrajectoryDirectory directory;
  const std::string decimal = NoMatchMessageOfFrame(directory, "12.5.png");
  EXPECT_NE(decimal.find("first frame '12.5' at 12.5 s"), std::string::npos) << decimal;
  const std::string integer = NoMatchMessageOfFrame(directory, "0042.png");
  EXPECT_NE(integer.find("first frame '0042' at 42 s"), std::string::npos) << integer;
}

TEST(OptimizationViewLoaderWithTrajectory, NamedFrameStemsAndStemsWithTwoDecimalPointsHaveNoTime) {
  const ScopedTrajectoryDirectory directory;
  const std::string named = NoMatchMessageOfFrame(directory, "frame_000001.png");
  EXPECT_NE(named.find("first frame 'frame_000001';"), std::string::npos) << named;
  const std::string dotted = NoMatchMessageOfFrame(directory, "1.2.3.png");
  EXPECT_NE(dotted.find("first frame '1.2.3';"), std::string::npos) << dotted;
}

TEST(OptimizationViewLoaderWithTrajectory, SkipsUnreadableFramesButKeepsTheOthers) {
  const ScopedTrajectoryDirectory directory;
  std::vector<std::filesystem::path> frames = {
      WriteFrame(directory.path(), "frame_000000.png", 10)};
  directory.WriteText("frame_000001.png", "not an image");
  frames.push_back(directory.path() / "frame_000001.png");
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);
  options.sampling().set_points_per_view(5);
  const ViewLoadingResult result = LoadFrames(NamedTrajectory(2), frames, directory.path(), options,
                                              std::make_shared<cache::ViewImageCache>());
  ASSERT_EQ(result.views().size(), 1u);
  ASSERT_EQ(result.skipped_images().size(), 1u);
  EXPECT_EQ(result.skipped_images()[0].name(), "frame_000001.png");
  EXPECT_EQ(result.skipped_images()[0].reason(), ViewImageSkipReason::kMissingFile);
  EXPECT_EQ(result.trajectory()->model()->point_positions().rows(), 5);
}

static std::vector<std::filesystem::path> WriteNamedFrames(const std::filesystem::path& directory,
                                                           int count) {
  std::vector<std::filesystem::path> frames;
  for (int index = 0; index < count; ++index) {
    frames.push_back(WriteFrame(directory, "frame_00000" + std::to_string(index) + ".png",
                                static_cast<std::uint8_t>(40 * index)));
  }
  return frames;
}

static ViewLoadingResult LoadTwoNamedFrames(const ScopedTrajectoryDirectory& directory,
                                            const domain::frame::CameraTrajectory& trajectory) {
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);
  options.sampling().set_points_per_view(5);
  return LoadFrames(trajectory, WriteNamedFrames(directory.path(), 2), directory.path(), options,
                    std::make_shared<cache::ViewImageCache>());
}

TEST(OptimizationViewLoaderWithTrajectory, TheModelNumbersOneCameraAndImagePerMatchedFrame) {
  const ScopedTrajectoryDirectory directory;
  domain::frame::CameraTrajectory trajectory = NamedTrajectory(2);
  trajectory.samples()[1].set_intrinsics(MakeIntrinsics(70.0, 71.0, 33.0, 25.0));
  const ViewLoadingResult result = LoadTwoNamedFrames(directory, trajectory);
  ASSERT_TRUE(result.trajectory().has_value());
  ASSERT_NE(result.trajectory()->model(), nullptr);
  const domain::frame::SparseModel& model = *result.trajectory()->model();
  ASSERT_EQ(model.cameras().size(), 2u);
  ASSERT_EQ(model.images().size(), 2u);
  EXPECT_EQ(model.images()[0].image_id(), 1u);
  EXPECT_EQ(model.images()[1].camera_id(), 2u);
  EXPECT_EQ(model.cameras().at(2).params(), (std::vector<double>{70.0, 71.0, 33.0, 25.0}));
  EXPECT_EQ(model.cameras().at(1).width(),
            static_cast<std::uint64_t>(TrajectoryFrameImage::kWidth_));
  EXPECT_EQ(model.cameras().at(1).height(),
            static_cast<std::uint64_t>(TrajectoryFrameImage::kHeight_));
}

TEST(OptimizationViewLoaderWithTrajectory, ModelImagesAreNamedAfterTheirMatchedFrames) {
  const ScopedTrajectoryDirectory directory;
  domain::frame::CameraTrajectory trajectory = NamedTrajectory(2);
  trajectory.samples()[0].set_name("other_0");
  const ViewLoadingResult result = LoadTwoNamedFrames(directory, trajectory);
  ASSERT_TRUE(result.trajectory().has_value());
  ASSERT_NE(result.trajectory()->model(), nullptr);
  ASSERT_EQ(result.trajectory()->model()->images().size(), 1u);
  EXPECT_EQ(result.trajectory()->model()->images()[0].name(), "frame_000001.png");
}

TEST(OptimizationViewLoaderWithTrajectory, ModelImagesInvertTheWorldFromCameraPoses) {
  const ScopedTrajectoryDirectory directory;
  const domain::frame::CameraTrajectory trajectory = NamedTrajectory(2);
  const ViewLoadingResult result = LoadTwoNamedFrames(directory, trajectory);
  ASSERT_TRUE(result.trajectory().has_value());
  ASSERT_NE(result.trajectory()->model(), nullptr);
  const std::vector<domain::frame::SparseImage>& images = result.trajectory()->model()->images();
  ASSERT_EQ(images.size(), 2u);
  EXPECT_TRUE(images[0].translation_camera_from_world().isApprox(Eigen::Vector3d(0, 0, -1)));
  EXPECT_TRUE(images[0].quaternion_camera_from_world().isApprox(Eigen::Vector4d(1, 0, 0, 0)));
  const Eigen::Matrix4d& pose = trajectory.samples()[1].world_from_camera();
  const Eigen::Matrix3d rotation = pose.topLeftCorner(3, 3).transpose();
  const Eigen::Vector3d translation = -rotation * pose.topRightCorner(3, 1);
  EXPECT_TRUE(images[1].translation_camera_from_world().isApprox(translation));
}

TEST(OptimizationViewLoaderWithTrajectory, ProgressRisesToOneOnTheCallingThreadWhileFramesLoad) {
  const ScopedTrajectoryDirectory directory;
  const std::vector<std::filesystem::path> frames = WriteNamedFrames(directory.path(), 3);
  const std::shared_ptr<RecordingProgressReporter> progress =
      std::make_shared<RecordingProgressReporter>();
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);
  options.sampling().set_points_per_view(5);
  options.set_progress_reporter(progress);
  const ViewLoadingResult result = LoadFrames(NamedTrajectory(3), frames, directory.path(), options,
                                              std::make_shared<cache::ViewImageCache>());
  ASSERT_EQ(result.views().size(), 3u);
  const std::vector<float> fractions = progress->fractions();
  const std::vector<std::thread::id> threads = progress->threads();
  ASSERT_FALSE(fractions.empty());
  EXPECT_FLOAT_EQ(fractions.back(), 1.0f);
  for (std::size_t index = 0; index < fractions.size(); ++index) {
    EXPECT_EQ(threads[index], std::this_thread::get_id());
    EXPECT_GT(fractions[index], 0.0f);
    if (index > 0) {
      EXPECT_GT(fractions[index], fractions[index - 1]);
    }
  }
}

TEST(OptimizationViewLoaderWithTrajectory, AStopBeforeLoadingIsACancellationWithoutViewsOrModel) {
  const ScopedTrajectoryDirectory directory;
  const std::vector<std::filesystem::path> frames = WriteNamedFrames(directory.path(), 3);
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);
  std::stop_source stop_source;
  stop_source.request_stop();
  const ViewLoadingResult result =
      LoadFrames(NamedTrajectory(3), frames, directory.path(), options,
                 std::make_shared<cache::ViewImageCache>(), stop_source.get_token());
  EXPECT_TRUE(result.views().empty());
  EXPECT_TRUE(result.image_names().empty());
  EXPECT_TRUE(result.skipped_images().empty());
  ASSERT_TRUE(result.trajectory().has_value());
  EXPECT_EQ(result.trajectory()->failure(), TrajectoryViewLoadingFailure::kNone);
  EXPECT_TRUE(result.trajectory()->failure_message().empty());
  EXPECT_EQ(result.trajectory()->model(), nullptr);
  EXPECT_EQ(result.trajectory()->matching().matches().size(), 3u);
  EXPECT_FALSE(result.trajectory()->used_depth());
}

TEST(OptimizationViewLoaderWithTrajectory, AStopDuringLoadingReturnsTheMatchingWithoutViews) {
  const ScopedTrajectoryDirectory directory;
  const std::vector<std::filesystem::path> frames = WriteNamedFrames(directory.path(), 3);
  std::stop_source stop_source;
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);
  options.set_progress_reporter(
      std::make_shared<core::module::test_support::StoppingProgressReporter>(stop_source));
  ViewLoadingResult result;
  tbb::task_arena single_thread(1);
  single_thread.execute([&frames, &directory, &options, &stop_source, &result] {
    result = LoadFrames(NamedTrajectory(3), frames, directory.path(), options,
                        std::make_shared<cache::ViewImageCache>(), stop_source.get_token());
  });
  EXPECT_TRUE(result.views().empty());
  EXPECT_TRUE(result.image_names().empty());
  EXPECT_TRUE(result.skipped_images().empty());
  ASSERT_TRUE(result.trajectory().has_value());
  EXPECT_EQ(result.trajectory()->failure(), TrajectoryViewLoadingFailure::kNone);
  EXPECT_TRUE(result.trajectory()->failure_message().empty());
  EXPECT_EQ(result.trajectory()->model(), nullptr);
  EXPECT_EQ(result.trajectory()->matching().matches().size(), 3u);
}

TEST(OptimizationViewLoaderWithTrajectory, ViewsKeepTheirDepthFramesForTheDepthTerm) {
  const ScopedTrajectoryDirectory directory;
  std::vector<std::filesystem::path> frames;
  for (int index = 0; index < 2; ++index) {
    frames.push_back(WriteFrame(directory.path(), "frame_00000" + std::to_string(index) + ".png",
                                static_cast<std::uint8_t>(60 * index)));
  }
  std::vector<Eigen::MatrixXf> depths;
  for (int index = 0; index < 2; ++index) {
    depths.push_back(Eigen::MatrixXf::Constant(12, 16, 1.5f + static_cast<float>(index)));
  }
  io::test_support::WriteDepthStream(directory.path() / "depth.bin", depths);
  const domain::frame::CameraTrajectory trajectory = NamedTrajectory(2);
  for (const auto& points : {TrajectoryInitialPoints::kDepth, TrajectoryInitialPoints::kViewRays}) {
    TrajectoryViewLoadingOptions options;
    options.set_max_long_side(0);
    options.set_depth_stream(DepthStreamOf(directory.path() / "depth.bin"));
    options.set_initial_points(points);
    const ViewLoadingResult result = LoadFrames(trajectory, frames, directory.path(), options,
                                                std::make_shared<cache::ViewImageCache>());
    ASSERT_EQ(result.views().size(), 2u);
    EXPECT_EQ(result.trajectory()->used_depth(), points == TrajectoryInitialPoints::kDepth);
    for (int index = 0; index < 2; ++index) {
      const Eigen::MatrixXf& depth = result.views()[static_cast<std::size_t>(index)].depth();
      ASSERT_EQ(depth.rows(), 12);
      ASSERT_EQ(depth.cols(), 16);
      EXPECT_FLOAT_EQ(depth(5, 7), 1.5f + static_cast<float>(index));
    }
  }
  TrajectoryViewLoadingOptions without;
  without.set_max_long_side(0);
  const ViewLoadingResult rays = LoadFrames(trajectory, frames, directory.path(), without,
                                            std::make_shared<cache::ViewImageCache>());
  EXPECT_EQ(rays.views()[0].depth().size(), 0);
}

struct DepthPointRun {
  static constexpr int kPointsPerView_ = 192;
  static constexpr int kShadeStep_ = 120;
  static constexpr int kBrightShade_ = 60;
};

static ViewLoadingResult LoadDepthFrames(const ScopedTrajectoryDirectory& directory,
                                         const std::vector<float>& depths_in_meters) {
  std::vector<std::filesystem::path> frames;
  std::vector<Eigen::MatrixXf> depths;
  for (std::size_t index = 0; index < depths_in_meters.size(); ++index) {
    frames.push_back(WriteFrame(directory.path(), "frame_00000" + std::to_string(index) + ".png",
                                static_cast<std::uint8_t>(DepthPointRun::kShadeStep_ * index)));
    depths.push_back(Eigen::MatrixXf::Constant(12, 16, depths_in_meters[index]));
  }
  io::test_support::WriteDepthStream(directory.path() / "depth.bin", depths);
  TrajectoryViewLoadingOptions options;
  options.set_max_long_side(0);
  options.set_depth_stream(DepthStreamOf(directory.path() / "depth.bin"));
  options.set_initial_points(TrajectoryInitialPoints::kDepth);
  options.sampling().set_points_per_view(DepthPointRun::kPointsPerView_);
  return LoadFrames(NamedTrajectory(static_cast<int>(depths_in_meters.size())), frames,
                    directory.path(), options, std::make_shared<cache::ViewImageCache>());
}

TEST(OptimizationViewLoaderWithTrajectory, InitialPointsStackPositionsAndColorsInViewOrder) {
  const ScopedTrajectoryDirectory directory;
  const ViewLoadingResult result = LoadDepthFrames(directory, {1.5f, 2.5f});
  ASSERT_EQ(result.views().size(), 2u);
  ASSERT_NE(result.trajectory()->model(), nullptr);
  const Eigen::MatrixXf& positions = result.trajectory()->model()->point_positions();
  const Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>& colors =
      result.trajectory()->model()->point_colors();
  ASSERT_EQ(positions.rows(), 2 * DepthPointRun::kPointsPerView_);
  for (const auto& row : {0, DepthPointRun::kPointsPerView_ - 1}) {
    EXPECT_NEAR(ToCamera(result.views()[0].camera(), positions.row(row).transpose()).z(), 1.5f,
                1e-4f);
    EXPECT_LT(colors(row, 1), DepthPointRun::kBrightShade_);
  }
  for (const auto& row : {DepthPointRun::kPointsPerView_, 2 * DepthPointRun::kPointsPerView_ - 1}) {
    EXPECT_NEAR(ToCamera(result.views()[1].camera(), positions.row(row).transpose()).z(), 2.5f,
                1e-4f);
    EXPECT_GE(colors(row, 1), DepthPointRun::kBrightShade_);
  }
}

TEST(OptimizationViewLoaderWithTrajectory, AViewWithoutPointsInTheDepthRangeAddsNone) {
  const ScopedTrajectoryDirectory directory;
  const ViewLoadingResult result = LoadDepthFrames(directory, {50.0f, 1.0f});
  ASSERT_EQ(result.views().size(), 2u);
  ASSERT_NE(result.trajectory()->model(), nullptr);
  const Eigen::MatrixXf& positions = result.trajectory()->model()->point_positions();
  ASSERT_EQ(positions.rows(), DepthPointRun::kPointsPerView_);
  EXPECT_NEAR(ToCamera(result.views()[1].camera(), positions.row(0).transpose()).z(), 1.0f, 1e-4f);
  EXPECT_GE(result.trajectory()->model()->point_colors()(0, 1), DepthPointRun::kBrightShade_);
}

}  // namespace phase::core::module
