#include "domain/frame/distorted_camera.h"

#include <gtest/gtest.h>

namespace phase::domain::frame {

TEST(LensDistortionTest, StartsWithoutDistortion) {
  const LensDistortion distortion;
  EXPECT_EQ(distortion.model(), LensDistortionModel::kNone);
  EXPECT_DOUBLE_EQ(distortion.k1(), 0.0);
  EXPECT_DOUBLE_EQ(distortion.k2(), 0.0);
  EXPECT_DOUBLE_EQ(distortion.k3(), 0.0);
  EXPECT_DOUBLE_EQ(distortion.k4(), 0.0);
  EXPECT_DOUBLE_EQ(distortion.k5(), 0.0);
  EXPECT_DOUBLE_EQ(distortion.k6(), 0.0);
  EXPECT_DOUBLE_EQ(distortion.p1(), 0.0);
  EXPECT_DOUBLE_EQ(distortion.p2(), 0.0);
}

TEST(LensDistortionTest, KeepsTheFieldsItIsGiven) {
  LensDistortion distortion;
  distortion.set_model(LensDistortionModel::kRadialTangential);
  distortion.set_k1(0.1);
  distortion.set_k2(0.2);
  distortion.set_k3(0.3);
  distortion.set_k4(0.4);
  distortion.set_k5(0.5);
  distortion.set_k6(0.6);
  distortion.set_p1(0.7);
  distortion.set_p2(0.8);
  EXPECT_EQ(distortion.model(), LensDistortionModel::kRadialTangential);
  EXPECT_DOUBLE_EQ(distortion.k1(), 0.1);
  EXPECT_DOUBLE_EQ(distortion.k2(), 0.2);
  EXPECT_DOUBLE_EQ(distortion.k3(), 0.3);
  EXPECT_DOUBLE_EQ(distortion.k4(), 0.4);
  EXPECT_DOUBLE_EQ(distortion.k5(), 0.5);
  EXPECT_DOUBLE_EQ(distortion.k6(), 0.6);
  EXPECT_DOUBLE_EQ(distortion.p1(), 0.7);
  EXPECT_DOUBLE_EQ(distortion.p2(), 0.8);
}

TEST(DistortedCameraTest, StartsWithAnEmptyPinholeAndNoDistortion) {
  const DistortedCamera camera;
  EXPECT_EQ(camera.pinhole(), PinholeCamera());
  EXPECT_EQ(camera.distortion().model(), LensDistortionModel::kNone);
}

TEST(DistortedCameraTest, KeepsAndEditsThePinholeAndTheDistortion) {
  PinholeCamera pinhole;
  pinhole.set_width(8);
  LensDistortion distortion;
  distortion.set_model(LensDistortionModel::kEquidistantFisheye);
  DistortedCamera camera;
  camera.set_pinhole(pinhole);
  camera.set_distortion(distortion);
  EXPECT_EQ(camera.pinhole(), pinhole);
  EXPECT_EQ(camera.distortion().model(), LensDistortionModel::kEquidistantFisheye);
  camera.pinhole().set_height(6);
  camera.distortion().set_k1(0.25);
  EXPECT_EQ(camera.pinhole().height(), 6);
  EXPECT_DOUBLE_EQ(camera.distortion().k1(), 0.25);
}

}  // namespace phase::domain::frame
