#include "core/io/pose_model/distorted_camera_converter.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/geometry/image/sparse_camera_distortion_calculator.h"
#include "core/io/pose_model/pinhole_camera_converter.h"
#include "core/io/pose_model/sparse_camera_model_catalog.h"

namespace phase::core::io {

std::optional<domain::frame::DistortedCamera> DistortedCameraConverter::Run(
    const domain::frame::SparseCamera& camera, const domain::frame::SparseImage& image) {
  if (!IsConvertible(camera)) {
    return std::nullopt;
  }
  const std::optional<domain::frame::PinholeCamera> pinhole =
      PinholeCameraConverter::Run(PinholeCameraOf(camera), image);
  if (!pinhole.has_value()) {
    return std::nullopt;
  }
  domain::frame::DistortedCamera result;
  result.set_pinhole(*pinhole);
  result.set_distortion(CalculateDistortion(camera));
  return result;
}

bool DistortedCameraConverter::IsDistorted(const domain::frame::SparseCamera& camera) {
  return IsConvertible(camera) &&
         CalculateDistortion(camera).model() != domain::frame::LensDistortionModel::kNone;
}

bool DistortedCameraConverter::IsConvertible(const domain::frame::SparseCamera& camera) {
  const int model_id = static_cast<int>(camera.model());
  const std::vector<double>& params = camera.params();
  return std::all_of(params.begin(), params.end(),
                     [](double value) { return std::isfinite(value); }) &&
         SparseCameraModelCatalog::IsSupported(model_id) &&
         params.size() == SparseCameraModelCatalog::ParameterCount(model_id);
}

domain::frame::SparseCamera DistortedCameraConverter::PinholeCameraOf(
    const domain::frame::SparseCamera& camera) {
  const std::vector<double>& params = camera.params();
  const std::size_t focal_count = camera.FocalCount();
  domain::frame::SparseCamera pinhole_camera = camera;
  pinhole_camera.set_model(domain::frame::SparseCameraModel::kPinhole);
  pinhole_camera.params() = {params[0], params[focal_count - 1], params[focal_count],
                             params[focal_count + 1]};
  return pinhole_camera;
}

domain::frame::LensDistortion DistortedCameraConverter::CalculateDistortion(
    const domain::frame::SparseCamera& camera) {
  const domain::frame::LensDistortion distortion =
      geometry::SparseCameraDistortionCalculator::Run(camera);
  if (distortion.model() == domain::frame::LensDistortionModel::kRadialTangential &&
      IsNegligible(distortion)) {
    return domain::frame::LensDistortion();
  }
  return distortion;
}

bool DistortedCameraConverter::IsNegligible(const domain::frame::LensDistortion& distortion) {
  const double coefficients[] = {distortion.k1(), distortion.k2(), distortion.k3(),
                                 distortion.k4(), distortion.k5(), distortion.k6(),
                                 distortion.p1(), distortion.p2()};
  for (const auto& coefficient : coefficients) {
    if (!(std::abs(coefficient) < kMaxNegligibleDistortion_)) {
      return false;
    }
  }
  return true;
}

}  // namespace phase::core::io
