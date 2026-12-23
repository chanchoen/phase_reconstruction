#ifndef CORE_IO_POSE_MODEL_SPARSE_MODEL_CAMERA_CALCULATOR_H_
#define CORE_IO_POSE_MODEL_SPARSE_MODEL_CAMERA_CALCULATOR_H_

#include <optional>
#include <string>
#include <vector>

#include "domain/frame/pinhole_camera.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class SparseModelCameras {
 public:
  const std::vector<std::string>& image_names() const;
  std::vector<std::string>& image_names();
  void set_image_names(const std::vector<std::string>& image_names);
  const std::vector<domain::frame::PinholeCamera>& cameras() const;
  std::vector<domain::frame::PinholeCamera>& cameras();
  void set_cameras(const std::vector<domain::frame::PinholeCamera>& cameras);
  const std::vector<std::string>& skipped_image_names() const;
  std::vector<std::string>& skipped_image_names();
  void set_skipped_image_names(const std::vector<std::string>& skipped_image_names);

 private:
  std::vector<std::string> image_names_;
  std::vector<domain::frame::PinholeCamera> cameras_;
  std::vector<std::string> skipped_image_names_;
};

class SparseModelCameraCalculator {
 public:
  static SparseModelCameras Run(const domain::frame::SparseModel& model);
  static std::vector<std::optional<domain::frame::PinholeCamera>> CalculateImageCameras(
      const domain::frame::SparseModel& model);
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_SPARSE_MODEL_CAMERA_CALCULATOR_H_
