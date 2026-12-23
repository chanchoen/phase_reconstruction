#include "apps/library/depth_estimator_factory_composer.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <stdexcept>
#include <string>

#include "infrastructure/depth/depth_anything_test_support.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::apps::library {

TEST(DepthEstimatorFactoryComposerTest, NamesTheFolderOfAMissingModel) {
  const phase::test_support::ScopedTempDirectory directory;
  std::string failure;
  try {
    DepthEstimatorFactoryComposer::Run(directory.path() / "models");
  } catch (const std::runtime_error& error) {
    failure = error.what();
  }
  EXPECT_NE(failure.find("depth_anything"), std::string::npos) << failure;
  EXPECT_NE(failure.find("is missing or damaged"), std::string::npos) << failure;
}

TEST(DepthEstimatorFactoryComposerTest, ComposesTheFactoryOfAnInstalledModel) {
  const phase::test_support::ScopedTempDirectory directory;
  const std::filesystem::path folder =
      directory.path() / "models" / DepthEstimatorFactoryComposer::kDepthModelFolder_;
  infrastructure::depth::test_support::WriteStubExport(folder);
  EXPECT_NE(DepthEstimatorFactoryComposer::Run(directory.path() / "models"), nullptr);
}

}  // namespace phase::apps::library
