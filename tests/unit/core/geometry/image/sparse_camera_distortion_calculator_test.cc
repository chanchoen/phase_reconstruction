#include "core/geometry/image/sparse_camera_distortion_calculator.h"

#include <gtest/gtest.h>

#include <vector>

namespace phase::core::geometry {

static domain::frame::SparseCamera Camera(domain::frame::SparseCameraModel model,
                                          const std::vector<double>& params) {
  domain::frame::SparseCamera camera;
  camera.set_model(model);
  camera.params() = params;
  return camera;
}

TEST(SparseCameraDistortionCalculatorTest, PinholeModelsHaveNoDistortion) {
  EXPECT_EQ(SparseCameraDistortionCalculator::Run(
                Camera(domain::frame::SparseCameraModel::kPinhole, {500.0, 510.0, 320.0, 240.0}))
                .model(),
            domain::frame::LensDistortionModel::kNone);
}

TEST(SparseCameraDistortionCalculatorTest, ReadsTheRadialCoefficientAfterTheSingleFocalLength) {
  const domain::frame::LensDistortion distortion = SparseCameraDistortionCalculator::Run(
      Camera(domain::frame::SparseCameraModel::kSimpleRadial, {500.0, 320.0, 240.0, 0.07}));
  EXPECT_EQ(distortion.model(), domain::frame::LensDistortionModel::kRadialTangential);
  EXPECT_DOUBLE_EQ(distortion.k1(), 0.07);
  EXPECT_DOUBLE_EQ(distortion.k2(), 0.0);
}

TEST(SparseCameraDistortionCalculatorTest, ReadsRadialAndTangentialCoefficientsOfOpencv) {
  const domain::frame::LensDistortion distortion = SparseCameraDistortionCalculator::Run(
      Camera(domain::frame::SparseCameraModel::kOpencv,
             {500.0, 510.0, 320.0, 240.0, 0.1, 0.02, 0.003, 0.004}));
  EXPECT_EQ(distortion.model(), domain::frame::LensDistortionModel::kRadialTangential);
  EXPECT_DOUBLE_EQ(distortion.k1(), 0.1);
  EXPECT_DOUBLE_EQ(distortion.k2(), 0.02);
  EXPECT_DOUBLE_EQ(distortion.p1(), 0.003);
  EXPECT_DOUBLE_EQ(distortion.p2(), 0.004);
}

TEST(SparseCameraDistortionCalculatorTest, ReadsFisheyeCoefficients) {
  const domain::frame::LensDistortion distortion = SparseCameraDistortionCalculator::Run(
      Camera(domain::frame::SparseCameraModel::kOpencvFisheye,
             {500.0, 510.0, 320.0, 240.0, 0.1, 0.2, 0.3, 0.4}));
  EXPECT_EQ(distortion.model(), domain::frame::LensDistortionModel::kEquidistantFisheye);
  EXPECT_DOUBLE_EQ(distortion.k4(), 0.4);
}

TEST(SparseCameraDistortionCalculatorTest, TooFewParametersGiveNoDistortion) {
  EXPECT_EQ(SparseCameraDistortionCalculator::Run(
                Camera(domain::frame::SparseCameraModel::kOpencv, {500.0, 510.0, 320.0, 240.0}))
                .model(),
            domain::frame::LensDistortionModel::kNone);
}

}  // namespace phase::core::geometry
