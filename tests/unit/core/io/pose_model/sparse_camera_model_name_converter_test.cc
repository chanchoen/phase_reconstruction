#include "core/io/pose_model/sparse_camera_model_name_converter.h"

#include <gtest/gtest.h>

namespace phase::core::io {

TEST(SparseCameraModelNameConverter, NamesEveryCameraModelId) {
  EXPECT_EQ(SparseCameraModelNameConverter::Run(0), "SIMPLE_PINHOLE");
  EXPECT_EQ(SparseCameraModelNameConverter::Run(1), "PINHOLE");
  EXPECT_EQ(SparseCameraModelNameConverter::Run(4), "OPENCV");
  EXPECT_EQ(SparseCameraModelNameConverter::Run(5), "OPENCV_FISHEYE");
  EXPECT_EQ(SparseCameraModelNameConverter::Run(10), "THIN_PRISM_FISHEYE");
  EXPECT_EQ(SparseCameraModelNameConverter::Run(11), "RAD_TAN_THIN_PRISM_FISHEYE");
}

TEST(SparseCameraModelNameConverter, NamesIdsOutsideTheTableAsUnknown) {
  EXPECT_EQ(SparseCameraModelNameConverter::Run(12), "UNKNOWN_12");
  EXPECT_EQ(SparseCameraModelNameConverter::Run(-1), "UNKNOWN_-1");
}

}  // namespace phase::core::io
