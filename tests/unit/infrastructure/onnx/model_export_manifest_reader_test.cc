#include "infrastructure/onnx/model_export_manifest_reader.h"

#include <gtest/gtest.h>

#include "core/io/path/atomic_file_writer.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::infrastructure::onnx {

using phase::test_support::ScopedTempDirectory;

TEST(ModelExportManifestReaderTest, ReadsAJsonObject) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / ModelExportManifestReader::kFileName_;
  ASSERT_TRUE(core::io::AtomicFileWriter::Run(path, "{\"model_id\": \"depth\"}"));

  const std::shared_ptr<const core::io::JsonValue> manifest = ModelExportManifestReader::Run(path);

  ASSERT_NE(manifest, nullptr);
  ASSERT_NE(manifest->Find("model_id"), nullptr);
  EXPECT_EQ(manifest->Find("model_id")->text(), "depth");
}

TEST(ModelExportManifestReaderTest, RejectsAMissingFileAndAJsonThatIsNoObject) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / ModelExportManifestReader::kFileName_;
  EXPECT_EQ(ModelExportManifestReader::Run(path), nullptr);
  ASSERT_TRUE(core::io::AtomicFileWriter::Run(path, "[1, 2]"));

  EXPECT_EQ(ModelExportManifestReader::Run(path), nullptr);
}

}  // namespace phase::infrastructure::onnx
