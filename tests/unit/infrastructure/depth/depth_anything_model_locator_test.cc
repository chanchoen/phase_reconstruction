#include "infrastructure/depth/depth_anything_model_locator.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "depth_anything_test_support.h"
#include "infrastructure/onnx/model_export_manifest_reader.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::infrastructure::depth {

using ::phase::test_support::ScopedTempDirectory;
using test_support::DepthAnythingStub;
using test_support::WriteStubExport;

TEST(DepthAnythingModelLocatorTest, FindsTheExportedModelAndItsIdentity) {
  const ScopedTempDirectory directory;
  WriteStubExport(directory.path());
  const DepthAnythingModelLocation location = DepthAnythingModelLocator::Run(directory.path());
  EXPECT_EQ(location.model_file(), directory.path() / DepthAnythingStub::kModelFile_);
  EXPECT_EQ(location.identity(), std::string("depth_anything_v1:") + DepthAnythingStub::kSha256_);
  EXPECT_TRUE(location.reason().empty());
}

TEST(DepthAnythingModelLocatorTest, SaysWhyThereIsNoModel) {
  const ScopedTempDirectory directory;
  EXPECT_NE(DepthAnythingModelLocator::Run(std::filesystem::path()).reason().find("unknown"),
            std::string::npos);
  const DepthAnythingModelLocation absent = DepthAnythingModelLocator::Run(directory.path());
  EXPECT_TRUE(absent.model_file().empty());
  EXPECT_TRUE(absent.identity().empty());
  EXPECT_NE(absent.reason().find("not installed"), std::string::npos);
  WriteStubExport(directory.path(), "depth_anything_v0");
  EXPECT_NE(DepthAnythingModelLocator::Run(directory.path())
                .reason()
                .find("is not a depth_anything_3_small depth_anything_v1 export"),
            std::string::npos);
  WriteStubExport(directory.path(), "depth_anything_v1", "sam3");
  EXPECT_TRUE(DepthAnythingModelLocator::Run(directory.path()).model_file().empty());
  WriteStubExport(directory.path());
  std::filesystem::remove(directory.path() / DepthAnythingStub::kModelFile_);
  EXPECT_NE(DepthAnythingModelLocator::Run(directory.path()).reason().find("is missing"),
            std::string::npos);
}

TEST(DepthAnythingModelLocatorTest, RefusesAManifestThatDoesNotNameOneFile) {
  const ScopedTempDirectory directory;
  std::ofstream(directory.path() / onnx::ModelExportManifestReader::kFileName_)
      << "{\"schema\": \"phasetransition.model_export_manifest/1\", "
      << "\"model_id\": \"depth_anything_3_small\", \"contract\": \"depth_anything_v1\", "
      << "\"files\": []}";
  EXPECT_NE(DepthAnythingModelLocator::Run(directory.path())
                .reason()
                .find("does not describe one model file"),
            std::string::npos);
  std::ofstream(directory.path() / onnx::ModelExportManifestReader::kFileName_) << "not json";
  EXPECT_TRUE(DepthAnythingModelLocator::Run(directory.path()).model_file().empty());
}

}  // namespace phase::infrastructure::depth
