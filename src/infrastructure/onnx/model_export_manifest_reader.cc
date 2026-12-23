#include "infrastructure/onnx/model_export_manifest_reader.h"

#include <optional>
#include <string>
#include <utility>

#include "core/io/json/json_document_reader.h"
#include "core/io/text/text_file_reader.h"

namespace phase::infrastructure::onnx {

std::shared_ptr<const core::io::JsonValue> ModelExportManifestReader::Run(
    const std::filesystem::path& manifest_path) {
  const std::optional<std::string> text = core::io::TextFileReader::Run(manifest_path);
  if (!text.has_value()) {
    return nullptr;
  }
  std::optional<core::io::JsonValue> manifest = core::io::JsonDocumentReader::Run(*text);
  if (!manifest.has_value() || !manifest->is_object()) {
    return nullptr;
  }
  return std::make_shared<const core::io::JsonValue>(std::move(*manifest));
}

}  // namespace phase::infrastructure::onnx
