#include "infrastructure/depth/depth_estimator_factory_with_depth_anything.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>

#include "depth_anything_test_support.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::infrastructure::depth {

using ::phase::test_support::ScopedTempDirectory;
using test_support::DepthAnythingStub;
using test_support::RecordingInferenceRuntime;
using test_support::WriteStubExport;

TEST(DepthEstimatorFactoryWithDepthAnythingTest, NeedsAnInferenceRuntime) {
  EXPECT_THROW(DepthEstimatorFactoryWithDepthAnything("models", nullptr), std::invalid_argument);
}

TEST(DepthEstimatorFactoryWithDepthAnythingTest, SaysWhyThereIsNoEstimator) {
  const ScopedTempDirectory directory;
  DepthEstimatorFactoryWithDepthAnything factory(directory.path(),
                                                 std::make_shared<RecordingInferenceRuntime>());
  const core::ports::DepthModel model = factory.Create();
  EXPECT_EQ(model.estimator(), nullptr);
  EXPECT_TRUE(model.identity().empty());
  EXPECT_NE(model.reason().find("not installed"), std::string::npos);
  EXPECT_TRUE(factory.ModelIdentity().empty());
}

TEST(DepthEstimatorFactoryWithDepthAnythingTest, KeepsOneEstimatorUntilTheModelIsReleased) {
  const ScopedTempDirectory directory;
  WriteStubExport(directory.path());
  const std::shared_ptr<RecordingInferenceRuntime> runtime =
      std::make_shared<RecordingInferenceRuntime>();
  DepthEstimatorFactoryWithDepthAnything factory(directory.path(), runtime);
  const std::string identity = std::string("depth_anything_v1:") + DepthAnythingStub::kSha256_;
  EXPECT_EQ(factory.ModelIdentity(), identity);
  const core::ports::DepthModel first = factory.Create();
  ASSERT_NE(first.estimator(), nullptr);
  EXPECT_EQ(first.identity(), identity);
  EXPECT_TRUE(first.reason().empty());
  EXPECT_TRUE(runtime->model_paths().empty());
  EXPECT_EQ(factory.Create().estimator(), first.estimator());
  factory.ReleaseModel();
  EXPECT_NE(factory.Create().estimator(), first.estimator());
}

TEST(DepthEstimatorFactoryWithDepthAnythingTest, HandsTheCompiledModelCacheToTheEstimator) {
  const ScopedTempDirectory directory;
  WriteStubExport(directory.path());
  const std::shared_ptr<RecordingInferenceRuntime> runtime =
      std::make_shared<RecordingInferenceRuntime>();
  DepthEstimatorFactoryWithDepthAnything factory(directory.path(), runtime, "cache");
  const core::ports::DepthModel model = factory.Create();
  ASSERT_NE(model.estimator(), nullptr);
  std::shared_ptr<domain::frame::RgbImage> image = std::make_shared<domain::frame::RgbImage>();
  image->set_width(4);
  image->set_height(4);
  image->pixels().assign(4 * 4 * 3, 0);
  static_cast<void>(model.estimator()->Estimate({image}));
  ASSERT_EQ(runtime->options().size(), 1u);
  EXPECT_EQ(runtime->options().front().compiled_model_cache_directory(),
            std::filesystem::path("cache"));
}

}  // namespace phase::infrastructure::depth
