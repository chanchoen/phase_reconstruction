#include "core/io/pose_model/pose_model_camera_table.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace phase::core::io {

bool PoseModelCameraTable::AddSupported(const domain::frame::SparseCamera& camera) {
  if (!CanAdd(camera) || camera.width() == 0 || camera.height() == 0) {
    return false;
  }
  cameras_.emplace(camera.camera_id(), camera);
  return true;
}

bool PoseModelCameraTable::AddSkipped(const domain::frame::SparseCamera& camera,
                                      std::string_view model_name) {
  if (!CanAdd(camera)) {
    return false;
  }
  skipped_camera_ids_.push_back(camera.camera_id());
  skipped_camera_models_.emplace(camera.camera_id(), std::string(model_name));
  return true;
}

bool PoseModelCameraTable::HasSupportedCamera(std::uint32_t camera_id) const {
  return cameras_.contains(camera_id);
}

bool PoseModelCameraTable::HasSkippedCamera(std::uint32_t camera_id) const {
  return skipped_camera_models_.contains(camera_id);
}

void PoseModelCameraTable::MoveInto(domain::frame::SparseModel* model) {
  model->cameras() = std::move(cameras_);
  model->skipped_camera_ids() = std::move(skipped_camera_ids_);
  model->skipped_camera_models() = std::move(skipped_camera_models_);
}

bool PoseModelCameraTable::CanAdd(const domain::frame::SparseCamera& camera) const {
  const bool is_duplicate =
      HasSupportedCamera(camera.camera_id()) || HasSkippedCamera(camera.camera_id());
  return !is_duplicate && HasFiniteParameters(camera);
}

bool PoseModelCameraTable::HasFiniteParameters(const domain::frame::SparseCamera& camera) {
  const std::vector<double>& params = camera.params();
  return std::all_of(params.begin(), params.end(),
                     [](double value) { return std::isfinite(value); });
}

}  // namespace phase::core::io
