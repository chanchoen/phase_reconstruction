#include "core/io/pose_model/sparse_camera_resolution_converter.h"

#include <vector>

namespace phase::core::io {

std::optional<domain::frame::SparseCamera> SparseCameraResolutionConverter::Run(
    const domain::frame::SparseCamera& camera, std::size_t width, std::size_t height) {
  const bool is_separate = HasSeparateFocalLengths(camera.model());
  const std::size_t scaled_count =
      is_separate ? kSeparateFocalParameterCount_ : kSingleFocalParameterCount_;
  if (camera.width() == 0 || camera.height() == 0 || width == 0 || height == 0 ||
      camera.params().size() < scaled_count) {
    return std::nullopt;
  }
  const double scale_x = static_cast<double>(width) / static_cast<double>(camera.width());
  const double scale_y = static_cast<double>(height) / static_cast<double>(camera.height());
  domain::frame::SparseCamera scaled = camera;
  scaled.set_width(width);
  scaled.set_height(height);
  std::vector<double>& params = scaled.params();
  if (is_separate) {
    params[0] *= scale_x;
    params[1] *= scale_y;
    params[2] *= scale_x;
    params[3] *= scale_y;
  } else {
    params[0] *= 0.5 * (scale_x + scale_y);
    params[1] *= scale_x;
    params[2] *= scale_y;
  }
  return scaled;
}

bool SparseCameraResolutionConverter::HasSeparateFocalLengths(
    domain::frame::SparseCameraModel model) {
  switch (model) {
    case domain::frame::SparseCameraModel::kPinhole:
    case domain::frame::SparseCameraModel::kOpencv:
    case domain::frame::SparseCameraModel::kOpencvFisheye:
    case domain::frame::SparseCameraModel::kFullOpencv:
      return true;
    default:
      return false;
  }
}

}  // namespace phase::core::io
