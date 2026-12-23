#include "infrastructure/depth/depth_estimator_with_depth_anything.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "depth_anything_test_support.h"

namespace phase::infrastructure::depth {

using test_support::DepthAnythingStub;
using test_support::RecordingInferenceRuntime;

static std::shared_ptr<const domain::frame::RgbImage> SolidImage(int width, int height,
                                                                 std::uint8_t red) {
  std::shared_ptr<domain::frame::RgbImage> image = std::make_shared<domain::frame::RgbImage>();
  image->set_width(width);
  image->set_height(height);
  image->pixels().assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3,
                         red);
  return image;
}

TEST(DepthEstimatorWithDepthAnythingTest, RunsAtTheModelGridAndReturnsOneMapPerImage) {
  const std::shared_ptr<RecordingInferenceRuntime> runtime =
      std::make_shared<RecordingInferenceRuntime>();
  DepthEstimatorWithDepthAnything estimator(runtime, "model.onnx");
  EXPECT_TRUE(runtime->model_paths().empty());
  const std::vector<core::ports::EstimatedDepth> estimates = estimator.Estimate(
      {SolidImage(80, 60, 51), SolidImage(80, 60, 102), SolidImage(80, 60, 153)});
  ASSERT_EQ(runtime->model_paths().size(), 1u);
  EXPECT_EQ(runtime->model_paths().front(), "model.onnx");
  const std::int64_t views_per_run =
      static_cast<std::int64_t>(DepthEstimatorWithDepthAnything::kViewsPerRun_);
  EXPECT_EQ(runtime->fixed_dimensions().front(),
            (std::map<std::string, std::int64_t>{
                {"views", views_per_run}, {"height", 378}, {"width", 504}}));
  const test_support::FakeDepthSession& session = *runtime->sessions().front();
  ASSERT_EQ(session.input_shapes().size(), 1u);
  EXPECT_EQ(session.input_shapes().front(),
            (std::vector<std::int64_t>{views_per_run, 3, 378, 504}));
  EXPECT_EQ(session.input_names().front(), "image");
  EXPECT_EQ(session.output_names(), (std::vector<std::string>{"depth", "confidence"}));
  ASSERT_EQ(estimates.size(), 3u);
  for (std::size_t view = 0; view < estimates.size(); ++view) {
    const float first = 51.0f * static_cast<float>(view + 1) * DepthAnythingStub::kCodeScale_;
    ASSERT_EQ(estimates[view].depth().rows(), 378);
    ASSERT_EQ(estimates[view].depth().cols(), 504);
    EXPECT_NEAR(estimates[view].depth()(0, 0), first, 1e-4f);
    EXPECT_NEAR(estimates[view].depth()(0, 3), first + 3.0f, 1e-4f);
    EXPECT_NEAR(estimates[view].depth()(2, 1), first + 2.0f * 504.0f + 1.0f, 1e-2f);
    ASSERT_EQ(estimates[view].confidence().rows(), 378);
    EXPECT_FLOAT_EQ(estimates[view].confidence()(377, 503), DepthAnythingStub::kConfidence_);
  }
}

TEST(DepthEstimatorWithDepthAnythingTest, RunsFourViewsAtATimeOnOneSession) {
  const std::shared_ptr<RecordingInferenceRuntime> runtime =
      std::make_shared<RecordingInferenceRuntime>();
  DepthEstimatorWithDepthAnything estimator(runtime, "model.onnx");
  std::vector<std::shared_ptr<const domain::frame::RgbImage>> images;
  for (int view = 0; view < 10; ++view) {
    images.push_back(SolidImage(40, 30, static_cast<std::uint8_t>(20 * (view + 1))));
  }
  const std::vector<core::ports::EstimatedDepth> estimates = estimator.Estimate(images);
  ASSERT_EQ(estimates.size(), 10u);
  EXPECT_EQ(runtime->model_paths().size(), 1u);
  EXPECT_EQ(runtime->sessions().front()->input_shapes().size(), 3u);
  EXPECT_NEAR(estimates[7].depth()(0, 0), 160.0f * DepthAnythingStub::kCodeScale_, 1e-4f);
  EXPECT_NEAR(estimates[9].depth()(0, 0), 200.0f * DepthAnythingStub::kCodeScale_, 1e-4f);
  static_cast<void>(estimator.Estimate({images.front()}));
  EXPECT_EQ(runtime->model_paths().size(), 1u);
}

TEST(DepthEstimatorWithDepthAnythingTest, LoadsTheModelAgainWhenThePictureSizeChanges) {
  const std::shared_ptr<RecordingInferenceRuntime> runtime =
      std::make_shared<RecordingInferenceRuntime>();
  DepthEstimatorWithDepthAnything estimator(runtime, "model.onnx");
  const std::vector<core::ports::EstimatedDepth> estimates =
      estimator.Estimate({SolidImage(80, 60, 10), SolidImage(80, 60, 20), SolidImage(60, 80, 30)});
  ASSERT_EQ(estimates.size(), 3u);
  ASSERT_EQ(runtime->fixed_dimensions().size(), 2u);
  EXPECT_EQ(runtime->fixed_dimensions()[1].at("height"), 504);
  EXPECT_EQ(runtime->fixed_dimensions()[1].at("width"), 378);
  EXPECT_EQ(estimates[1].depth().cols(), 504);
  EXPECT_EQ(estimates[2].depth().rows(), 504);
  EXPECT_EQ(estimates[2].depth().cols(), 378);
  EXPECT_NEAR(estimates[2].depth()(0, 0), 30.0f * DepthAnythingStub::kCodeScale_, 1e-4f);
}

TEST(DepthEstimatorWithDepthAnythingTest,
     FoldsTheWeightsKeepsThemUnfusedAndFixesTheViewsAndThePictureSize) {
  const std::shared_ptr<RecordingInferenceRuntime> runtime =
      std::make_shared<RecordingInferenceRuntime>();
  DepthEstimatorWithDepthAnything estimator(runtime, "model.onnx", "cache");
  static_cast<void>(estimator.Estimate({SolidImage(80, 60, 10), SolidImage(60, 80, 20)}));
  ASSERT_EQ(runtime->options().size(), 2u);
  EXPECT_TRUE(runtime->options()[0].is_quantized_weight_folding());
  EXPECT_FALSE(runtime->options()[0].is_coreml_matmul_add_fusion());
  EXPECT_EQ(runtime->options()[0].compiled_model_cache_directory(), std::filesystem::path("cache"));
  EXPECT_EQ(runtime->options()[0].fixed_dimensions().at("views"),
            static_cast<std::int64_t>(DepthEstimatorWithDepthAnything::kViewsPerRun_));
  EXPECT_EQ(runtime->options()[0].fixed_dimensions().at("width"), 504);
  EXPECT_EQ(runtime->options()[0].fixed_dimensions().at("height"), 378);
  EXPECT_EQ(runtime->options()[1].fixed_dimensions().at("width"), 378);
  EXPECT_EQ(runtime->options()[1].fixed_dimensions().at("height"), 504);
}

TEST(DepthEstimatorWithDepthAnythingTest, CompilesWithoutACacheWhenNoneIsGiven) {
  const std::shared_ptr<RecordingInferenceRuntime> runtime =
      std::make_shared<RecordingInferenceRuntime>();
  DepthEstimatorWithDepthAnything estimator(runtime, "model.onnx");
  static_cast<void>(estimator.Estimate({SolidImage(80, 60, 10)}));
  ASSERT_EQ(runtime->options().size(), 1u);
  EXPECT_TRUE(runtime->options().front().is_quantized_weight_folding());
  EXPECT_TRUE(runtime->options().front().compiled_model_cache_directory().empty());
}

TEST(DepthEstimatorWithDepthAnythingTest, RefusesAnEmptyImageOrAMissingRuntime) {
  const std::shared_ptr<RecordingInferenceRuntime> runtime =
      std::make_shared<RecordingInferenceRuntime>();
  DepthEstimatorWithDepthAnything estimator(runtime, "model.onnx");
  EXPECT_THROW(estimator.Estimate({nullptr}), std::invalid_argument);
  EXPECT_THROW(estimator.Estimate({std::make_shared<domain::frame::RgbImage>()}),
               std::invalid_argument);
  EXPECT_TRUE(estimator.Estimate({}).empty());
  EXPECT_THROW(DepthEstimatorWithDepthAnything(nullptr, "model.onnx"), std::invalid_argument);
}

}  // namespace phase::infrastructure::depth
