#ifndef INFRASTRUCTURE_DEPTH_DEPTH_ANYTHING_MODEL_LOCATOR_H_
#define INFRASTRUCTURE_DEPTH_DEPTH_ANYTHING_MODEL_LOCATOR_H_

#include <filesystem>
#include <string>
#include <string_view>

#include "core/io/json/json_value.h"

namespace phase::infrastructure::depth {

class DepthAnythingModelLocation {
 public:
  const std::filesystem::path& model_file() const;
  void set_model_file(const std::filesystem::path& model_file);
  const std::string& identity() const;
  void set_identity(const std::string& identity);
  const std::string& reason() const;
  void set_reason(const std::string& reason);

 private:
  std::filesystem::path model_file_;
  std::string identity_;
  std::string reason_;
};

class DepthAnythingModelLocator {
 public:
  static DepthAnythingModelLocation Run(const std::filesystem::path& directory);

  static constexpr const char* kModelId_ = "depth_anything_3_small";
  static constexpr const char* kContract_ = "depth_anything_v1";

 private:
  static DepthAnythingModelLocation GenerateMissingLocation(const std::string& problem);
  static bool IsDepthExport(const core::io::JsonValue& manifest);
  static std::string ReadStringMember(const core::io::JsonValue& value, std::string_view key);
};

}  // namespace phase::infrastructure::depth

#endif  // INFRASTRUCTURE_DEPTH_DEPTH_ANYTHING_MODEL_LOCATOR_H_
