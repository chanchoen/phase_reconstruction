#include "core/io/pose_model/pinhole_camera_converter.h"

#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include "core/geometry/transform/rotation_converter.h"

namespace phase::core::io {

std::optional<domain::frame::PinholeCamera> PinholeCameraConverter::Run(
    const domain::frame::SparseCamera& camera, const domain::frame::SparseImage& image) {
  if (image.camera_id() != camera.camera_id()) {
    return std::nullopt;
  }
  const std::uint64_t max_size = static_cast<std::uint64_t>(std::numeric_limits<int>::max());
  if (camera.width() == 0 || camera.height() == 0 || camera.width() > max_size ||
      camera.height() > max_size) {
    return std::nullopt;
  }
  const double quaternion_norm = image.quaternion_camera_from_world().norm();
  if (!std::isfinite(quaternion_norm) || quaternion_norm < kMinQuaternionNorm_ ||
      !image.translation_camera_from_world().allFinite()) {
    return std::nullopt;
  }

  const std::vector<double>& params = camera.params();
  double fx = 0.0;
  double fy = 0.0;
  double cx = 0.0;
  double cy = 0.0;
  switch (camera.model()) {
    case domain::frame::SparseCameraModel::kSimplePinhole:
    case domain::frame::SparseCameraModel::kSimpleRadial:
    case domain::frame::SparseCameraModel::kRadial: {
      const std::size_t expected =
          camera.model() == domain::frame::SparseCameraModel::kSimplePinhole
              ? kSimplePinholeParameterCount_
          : camera.model() == domain::frame::SparseCameraModel::kSimpleRadial
              ? kSimpleRadialParameterCount_
              : kRadialParameterCount_;
      if (params.size() != expected ||
          !HasNegligibleDistortion(camera, kSimplePinholeParameterCount_)) {
        return std::nullopt;
      }
      fx = params[0];
      fy = params[0];
      cx = params[1];
      cy = params[2];
      break;
    }
    case domain::frame::SparseCameraModel::kPinhole:
    case domain::frame::SparseCameraModel::kOpencv:
    case domain::frame::SparseCameraModel::kFullOpencv: {
      const std::size_t expected = camera.model() == domain::frame::SparseCameraModel::kPinhole
                                       ? kPinholeParameterCount_
                                   : camera.model() == domain::frame::SparseCameraModel::kOpencv
                                       ? kOpencvParameterCount_
                                       : kFullOpencvParameterCount_;
      if (params.size() != expected || !HasNegligibleDistortion(camera, kPinholeParameterCount_)) {
        return std::nullopt;
      }
      fx = params[0];
      fy = params[1];
      cx = params[2];
      cy = params[3];
      break;
    }
    default:
      return std::nullopt;
  }

  domain::frame::PinholeCamera pinhole;
  pinhole.set_width(static_cast<int>(camera.width()));
  pinhole.set_height(static_cast<int>(camera.height()));
  pinhole.set_fx(static_cast<float>(fx));
  pinhole.set_fy(static_cast<float>(fy));
  pinhole.set_cx(static_cast<float>(cx));
  pinhole.set_cy(static_cast<float>(cy));
  pinhole.rotation_camera_from_world() =
      geometry::RotationConverter::ToMatrix(image.quaternion_camera_from_world()).cast<float>();
  pinhole.translation_camera_from_world() = image.translation_camera_from_world().cast<float>();
  if (!pinhole.IsValid() || !std::isfinite(pinhole.fx()) || !std::isfinite(pinhole.fy()) ||
      !std::isfinite(pinhole.cx()) || !std::isfinite(pinhole.cy())) {
    return std::nullopt;
  }
  return pinhole;
}

bool PinholeCameraConverter::HasNegligibleDistortion(const domain::frame::SparseCamera& camera,
                                                     std::size_t first_distortion) {
  const std::vector<double>& params = camera.params();
  for (std::size_t index = first_distortion; index < params.size(); ++index) {
    if (!(std::abs(params[index]) < kMaxNegligibleDistortion_)) {
      return false;
    }
  }
  return true;
}

}  // namespace phase::core::io
