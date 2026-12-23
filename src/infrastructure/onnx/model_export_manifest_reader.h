#ifndef INFRASTRUCTURE_ONNX_MODEL_EXPORT_MANIFEST_READER_H_
#define INFRASTRUCTURE_ONNX_MODEL_EXPORT_MANIFEST_READER_H_

#include <filesystem>
#include <memory>

#include "core/io/json/json_value.h"

namespace phase::infrastructure::onnx {

class ModelExportManifestReader {
 public:
  static std::shared_ptr<const core::io::JsonValue> Run(const std::filesystem::path& manifest_path);

  static constexpr const char* kFileName_ = "manifest.json";
  static constexpr const char* kSchema_ = "phasetransition.model_export_manifest/1";
};

}  // namespace phase::infrastructure::onnx

#endif  // INFRASTRUCTURE_ONNX_MODEL_EXPORT_MANIFEST_READER_H_
