#include "core/io/pose_model/sparse_model_camera_calculator.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>

#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "core/io/pose_model/distorted_camera_converter.h"
#include "core/io/pose_model/pinhole_camera_converter.h"
#include "domain/frame/distorted_camera.h"

namespace phase::core::io {

SparseModelCameras SparseModelCameraCalculator::Run(const domain::frame::SparseModel& model) {
  SparseModelCameras cameras;
  std::vector<std::string>& image_names = cameras.image_names();
  std::vector<domain::frame::PinholeCamera>& pinhole_cameras = cameras.cameras();
  std::vector<std::string>& skipped_image_names = cameras.skipped_image_names();
  const std::vector<std::optional<domain::frame::PinholeCamera>> image_cameras =
      CalculateImageCameras(model);
  const std::vector<domain::frame::SparseImage>& images = model.images();
  for (std::size_t index = 0; index < images.size(); ++index) {
    if (image_cameras[index].has_value()) {
      image_names.push_back(images[index].name());
      pinhole_cameras.push_back(*image_cameras[index]);
    } else {
      skipped_image_names.push_back(images[index].name());
    }
  }
  return cameras;
}

std::vector<std::optional<domain::frame::PinholeCamera>>
SparseModelCameraCalculator::CalculateImageCameras(const domain::frame::SparseModel& model) {
  std::vector<std::optional<domain::frame::PinholeCamera>> image_cameras;
  image_cameras.reserve(model.images().size());
  std::map<std::uint32_t, std::optional<geometry::UndistortedPinholeIntrinsics>> undistorted;
  const std::map<std::uint32_t, domain::frame::SparseCamera>& sparse_cameras = model.cameras();
  for (const auto& image : model.images()) {
    const std::map<std::uint32_t, domain::frame::SparseCamera>::const_iterator sparse_camera =
        sparse_cameras.find(image.camera_id());
    std::optional<domain::frame::PinholeCamera> camera;
    if (sparse_camera != sparse_cameras.end()) {
      camera = PinholeCameraConverter::Run(sparse_camera->second, image);
      if (!camera.has_value()) {
        const std::optional<domain::frame::DistortedCamera> distorted =
            DistortedCameraConverter::Run(sparse_camera->second, image);
        if (distorted.has_value()) {
          if (!undistorted.contains(image.camera_id())) {
            undistorted.emplace(image.camera_id(),
                                geometry::UndistortedPinholeIntrinsicsCalculator::Run(*distorted));
          }
          const std::optional<geometry::UndistortedPinholeIntrinsics>& intrinsics =
              undistorted.at(image.camera_id());
          if (intrinsics.has_value()) {
            camera = intrinsics->camera();
            camera->rotation_camera_from_world() =
                distorted->pinhole().rotation_camera_from_world();
            camera->translation_camera_from_world() =
                distorted->pinhole().translation_camera_from_world();
          }
        }
      }
    }
    image_cameras.push_back(std::move(camera));
  }
  return image_cameras;
}

const std::vector<std::string>& SparseModelCameras::image_names() const {
  return image_names_;
}

std::vector<std::string>& SparseModelCameras::image_names() {
  return image_names_;
}

void SparseModelCameras::set_image_names(const std::vector<std::string>& image_names) {
  image_names_ = image_names;
}

const std::vector<domain::frame::PinholeCamera>& SparseModelCameras::cameras() const {
  return cameras_;
}

std::vector<domain::frame::PinholeCamera>& SparseModelCameras::cameras() {
  return cameras_;
}

void SparseModelCameras::set_cameras(const std::vector<domain::frame::PinholeCamera>& cameras) {
  cameras_ = cameras;
}

const std::vector<std::string>& SparseModelCameras::skipped_image_names() const {
  return skipped_image_names_;
}

std::vector<std::string>& SparseModelCameras::skipped_image_names() {
  return skipped_image_names_;
}

void SparseModelCameras::set_skipped_image_names(
    const std::vector<std::string>& skipped_image_names) {
  skipped_image_names_ = skipped_image_names;
}

}  // namespace phase::core::io
