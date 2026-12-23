#include "infrastructure/depth/depth_anything_model_locator.h"

#include <memory>
#include <system_error>

#include "core/io/path/path_text_converter.h"
#include "infrastructure/onnx/model_export_manifest_reader.h"

namespace phase::infrastructure::depth {

const std::filesystem::path& DepthAnythingModelLocation::model_file() const {
  return model_file_;
}

void DepthAnythingModelLocation::set_model_file(const std::filesystem::path& model_file) {
  model_file_ = model_file;
}

const std::string& DepthAnythingModelLocation::identity() const {
  return identity_;
}

void DepthAnythingModelLocation::set_identity(const std::string& identity) {
  identity_ = identity;
}

const std::string& DepthAnythingModelLocation::reason() const {
  return reason_;
}

void DepthAnythingModelLocation::set_reason(const std::string& reason) {
  reason_ = reason;
}

DepthAnythingModelLocation DepthAnythingModelLocator::Run(const std::filesystem::path& directory) {
  if (directory.empty()) {
    return GenerateMissingLocation("The depth model folder is unknown.");
  }
  const std::filesystem::path manifest_path =
      directory / onnx::ModelExportManifestReader::kFileName_;
  std::error_code error;
  if (!std::filesystem::is_regular_file(manifest_path, error)) {
    return GenerateMissingLocation("The depth model is not installed ('" +
                                   core::io::PathTextConverter::Run(manifest_path) +
                                   "' is missing).");
  }
  const std::shared_ptr<const core::io::JsonValue> manifest =
      onnx::ModelExportManifestReader::Run(manifest_path);
  if (manifest == nullptr || !IsDepthExport(*manifest)) {
    return GenerateMissingLocation("'" + core::io::PathTextConverter::Run(manifest_path) +
                                   "' is not a " + kModelId_ + " " + kContract_ + " export.");
  }
  const core::io::JsonValue* files = manifest->Find("files");
  if (files == nullptr || !files->is_array() || files->elements().size() != 1) {
    return GenerateMissingLocation("'" + core::io::PathTextConverter::Run(manifest_path) +
                                   "' does not describe one model file.");
  }
  const core::io::JsonValue& entry = files->elements().front();
  const std::string file = ReadStringMember(entry, "file");
  const std::string hash = ReadStringMember(entry, "sha256");
  if (file.empty() || hash.empty() || !std::filesystem::is_regular_file(directory / file, error)) {
    return GenerateMissingLocation("The depth model file named by '" +
                                   core::io::PathTextConverter::Run(manifest_path) +
                                   "' is missing.");
  }
  DepthAnythingModelLocation location;
  location.set_model_file(directory / file);
  location.set_identity(std::string(kContract_) + ":" + hash);
  return location;
}

DepthAnythingModelLocation DepthAnythingModelLocator::GenerateMissingLocation(
    const std::string& problem) {
  DepthAnythingModelLocation location;
  location.set_reason(problem + " A CMake project gets it with phase_package_depth_model.");
  return location;
}

bool DepthAnythingModelLocator::IsDepthExport(const core::io::JsonValue& manifest) {
  return ReadStringMember(manifest, "schema") == onnx::ModelExportManifestReader::kSchema_ &&
         ReadStringMember(manifest, "model_id") == kModelId_ &&
         ReadStringMember(manifest, "contract") == kContract_;
}

std::string DepthAnythingModelLocator::ReadStringMember(const core::io::JsonValue& value,
                                                        std::string_view key) {
  const core::io::JsonValue* member = value.Find(key);
  return member != nullptr && member->is_string() ? member->text() : std::string();
}

}  // namespace phase::infrastructure::depth
