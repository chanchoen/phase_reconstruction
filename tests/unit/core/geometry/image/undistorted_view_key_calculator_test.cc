#include "core/geometry/image/undistorted_view_key_calculator.h"

#include <gtest/gtest.h>

#include <string>

#include "core/geometry/image/undistorted_pinhole_intrinsics_calculator.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::geometry {

static domain::frame::SparseCamera MakeFisheyeCamera() {
  domain::frame::SparseCamera camera;
  camera.set_camera_id(3);
  camera.set_model(domain::frame::SparseCameraModel::kOpencvFisheye);
  camera.set_width(64);
  camera.set_height(48);
  camera.set_params({22.0, 22.5, 32.3, 23.7, 0.05, 0.01, 0.0, 0.0});
  return camera;
}

static UndistortedPinholeIntrinsics MakeIntrinsics() {
  UndistortedPinholeIntrinsics intrinsics;
  intrinsics.camera().set_width(64);
  intrinsics.camera().set_height(48);
  intrinsics.camera().set_fx(16.5f);
  intrinsics.camera().set_fy(16.875f);
  intrinsics.camera().set_cx(32.3f);
  intrinsics.camera().set_cy(23.7f);
  return intrinsics;
}

TEST(UndistortedViewKeyCalculatorTest, DescribesTheLensThePinholeTheCropAndTheSize) {
  const std::string key =
      UndistortedViewKeyCalculator::Run(MakeFisheyeCamera(), MakeIntrinsics(), 800);
  EXPECT_EQ(key.rfind("phase undistorted view v1\ncamera 5 64 48 22 22.5 ", 0), 0u) << key;
  EXPECT_NE(key.find("\npinhole 16.5 16.875 "), std::string::npos) << key;
  EXPECT_NE(key.find(std::string("\ncrop ") + UndistortedPinholeIntrinsicsCalculator::kCropRule_ +
                     "\nfilter bilinear\nmax_long_side 800\n"),
            std::string::npos)
      << key;
}

TEST(UndistortedViewKeyCalculatorTest, AnyChangeOfLensOrSizeGivesAnotherKey) {
  const std::string key =
      UndistortedViewKeyCalculator::Run(MakeFisheyeCamera(), MakeIntrinsics(), 800);
  EXPECT_EQ(UndistortedViewKeyCalculator::Run(MakeFisheyeCamera(), MakeIntrinsics(), 800), key);
  EXPECT_NE(UndistortedViewKeyCalculator::Run(MakeFisheyeCamera(), MakeIntrinsics(), 400), key);
  domain::frame::SparseCamera changed_lens = MakeFisheyeCamera();
  changed_lens.params()[4] = 0.06;
  EXPECT_NE(UndistortedViewKeyCalculator::Run(changed_lens, MakeIntrinsics(), 800), key);
  UndistortedPinholeIntrinsics changed_focal = MakeIntrinsics();
  changed_focal.camera().set_fx(17.0f);
  EXPECT_NE(UndistortedViewKeyCalculator::Run(MakeFisheyeCamera(), changed_focal, 800), key);
}

}  // namespace phase::core::geometry
