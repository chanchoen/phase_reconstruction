#include "core/io/pose_model/sparse_camera_model_name_converter.h"

#include <cstddef>

namespace phase::core::io {

std::string SparseCameraModelNameConverter::Run(int model_id) {
  if (model_id < 0 || model_id >= static_cast<int>(kNames_.size())) {
    return "UNKNOWN_" + std::to_string(model_id);
  }
  return std::string(kNames_[static_cast<std::size_t>(model_id)]);
}

}  // namespace phase::core::io
