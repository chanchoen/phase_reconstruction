#include "core/io/pose_model/sparse_camera_model_catalog.h"

#include "core/io/pose_model/sparse_camera_model_name_converter.h"

namespace phase::core::io {

std::optional<std::size_t> SparseCameraModelCatalog::ParameterCount(int model_id) {
  if (model_id < 0 || model_id >= static_cast<int>(kParameterCounts_.size())) {
    return std::nullopt;
  }
  return kParameterCounts_[static_cast<std::size_t>(model_id)];
}

bool SparseCameraModelCatalog::IsSupported(int model_id) {
  for (const auto& model : kSupportedModels_) {
    if (model_id == static_cast<int>(model)) {
      return true;
    }
  }
  return false;
}

std::optional<int> SparseCameraModelCatalog::SupportedIdForName(std::string_view name) {
  for (const auto& model : kSupportedModels_) {
    const int model_id = static_cast<int>(model);
    if (SparseCameraModelNameConverter::Run(model_id) == name) {
      return model_id;
    }
  }
  return std::nullopt;
}

}  // namespace phase::core::io
