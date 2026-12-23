#ifndef CORE_IO_POSE_MODEL_SPARSE_CAMERA_RESOLUTION_CONVERTER_H_
#define CORE_IO_POSE_MODEL_SPARSE_CAMERA_RESOLUTION_CONVERTER_H_

#include <cstddef>
#include <optional>

#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class SparseCameraResolutionConverter {
 public:
  static std::optional<domain::frame::SparseCamera> Run(const domain::frame::SparseCamera& camera,
                                                        std::size_t width, std::size_t height);

 private:
  static bool HasSeparateFocalLengths(domain::frame::SparseCameraModel model);

  static constexpr std::size_t kSingleFocalParameterCount_ = 3;
  static constexpr std::size_t kSeparateFocalParameterCount_ = 4;
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_SPARSE_CAMERA_RESOLUTION_CONVERTER_H_
