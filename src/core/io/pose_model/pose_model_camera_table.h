#ifndef CORE_IO_POSE_MODEL_POSE_MODEL_CAMERA_TABLE_H_
#define CORE_IO_POSE_MODEL_POSE_MODEL_CAMERA_TABLE_H_

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class PoseModelCameraTable {
 public:
  bool AddSupported(const domain::frame::SparseCamera& camera);
  bool AddSkipped(const domain::frame::SparseCamera& camera, std::string_view model_name);
  bool HasSupportedCamera(std::uint32_t camera_id) const;
  bool HasSkippedCamera(std::uint32_t camera_id) const;
  void MoveInto(domain::frame::SparseModel* model);

 private:
  bool CanAdd(const domain::frame::SparseCamera& camera) const;
  static bool HasFiniteParameters(const domain::frame::SparseCamera& camera);

  std::map<std::uint32_t, domain::frame::SparseCamera> cameras_;
  std::vector<std::uint32_t> skipped_camera_ids_;
  std::map<std::uint32_t, std::string> skipped_camera_models_;
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_POSE_MODEL_CAMERA_TABLE_H_
