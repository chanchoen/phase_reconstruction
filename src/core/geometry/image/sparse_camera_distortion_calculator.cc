#include "core/geometry/image/sparse_camera_distortion_calculator.h"

#include <vector>

namespace phase::core::geometry {

domain::frame::LensDistortion SparseCameraDistortionCalculator::Run(
    const domain::frame::SparseCamera& camera) {
  domain::frame::LensDistortion distortion;
  const std::size_t first =
      camera.FocalCount() + domain::frame::SparseCamera::kPrincipalPointValueCount_;
  const std::size_t count = camera.DistortionCoefficientCount();
  if (count == 0 || camera.params().size() < first + count) {
    return distortion;
  }
  const std::span<const double> coefficients =
      std::span<const double>(camera.params()).subspan(first, count);
  switch (camera.model()) {
    case domain::frame::SparseCameraModel::kSimpleRadial:
      distortion.set_model(domain::frame::LensDistortionModel::kRadialTangential);
      distortion.set_k1(coefficients[0]);
      break;
    case domain::frame::SparseCameraModel::kRadial:
      distortion.set_model(domain::frame::LensDistortionModel::kRadialTangential);
      distortion.set_k1(coefficients[0]);
      distortion.set_k2(coefficients[1]);
      break;
    case domain::frame::SparseCameraModel::kOpencv:
      distortion = CalculateOpencvDistortion(coefficients);
      break;
    case domain::frame::SparseCameraModel::kFullOpencv:
      distortion = CalculateFullOpencvDistortion(coefficients);
      break;
    case domain::frame::SparseCameraModel::kOpencvFisheye:
      distortion.set_model(domain::frame::LensDistortionModel::kEquidistantFisheye);
      distortion.set_k1(coefficients[0]);
      distortion.set_k2(coefficients[1]);
      distortion.set_k3(coefficients[2]);
      distortion.set_k4(coefficients[3]);
      break;
    case domain::frame::SparseCameraModel::kSimpleRadialFisheye:
      distortion.set_model(domain::frame::LensDistortionModel::kEquidistantFisheye);
      distortion.set_k1(coefficients[0]);
      break;
    case domain::frame::SparseCameraModel::kRadialFisheye:
      distortion.set_model(domain::frame::LensDistortionModel::kEquidistantFisheye);
      distortion.set_k1(coefficients[0]);
      distortion.set_k2(coefficients[1]);
      break;
    default:
      break;
  }
  return distortion;
}

domain::frame::LensDistortion SparseCameraDistortionCalculator::CalculateOpencvDistortion(
    std::span<const double> coefficients) {
  domain::frame::LensDistortion distortion;
  distortion.set_model(domain::frame::LensDistortionModel::kRadialTangential);
  distortion.set_k1(coefficients[0]);
  distortion.set_k2(coefficients[1]);
  distortion.set_p1(coefficients[2]);
  distortion.set_p2(coefficients[3]);
  return distortion;
}

domain::frame::LensDistortion SparseCameraDistortionCalculator::CalculateFullOpencvDistortion(
    std::span<const double> coefficients) {
  domain::frame::LensDistortion distortion = CalculateOpencvDistortion(coefficients);
  distortion.set_k3(coefficients[kFullOpencvExtraOffset_]);
  distortion.set_k4(coefficients[kFullOpencvExtraOffset_ + 1]);
  distortion.set_k5(coefficients[kFullOpencvExtraOffset_ + 2]);
  distortion.set_k6(coefficients[kFullOpencvExtraOffset_ + 3]);
  return distortion;
}

}  // namespace phase::core::geometry
