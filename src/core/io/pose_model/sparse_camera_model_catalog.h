#ifndef CORE_IO_POSE_MODEL_SPARSE_CAMERA_MODEL_CATALOG_H_
#define CORE_IO_POSE_MODEL_SPARSE_CAMERA_MODEL_CATALOG_H_

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class SparseCameraModelCatalog {
 public:
  static std::optional<std::size_t> ParameterCount(int model_id);
  static bool IsSupported(int model_id);
  static std::optional<int> SupportedIdForName(std::string_view name);

 private:
  static constexpr std::array<std::size_t, 12> kParameterCounts_ = {3,  4, 4, 5, 8,  8,
                                                                    12, 5, 4, 5, 12, 16};
  static constexpr std::array<domain::frame::SparseCameraModel, 9> kSupportedModels_ = {
      domain::frame::SparseCameraModel::kSimplePinhole,
      domain::frame::SparseCameraModel::kPinhole,
      domain::frame::SparseCameraModel::kSimpleRadial,
      domain::frame::SparseCameraModel::kRadial,
      domain::frame::SparseCameraModel::kOpencv,
      domain::frame::SparseCameraModel::kOpencvFisheye,
      domain::frame::SparseCameraModel::kFullOpencv,
      domain::frame::SparseCameraModel::kSimpleRadialFisheye,
      domain::frame::SparseCameraModel::kRadialFisheye};
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_SPARSE_CAMERA_MODEL_CATALOG_H_
