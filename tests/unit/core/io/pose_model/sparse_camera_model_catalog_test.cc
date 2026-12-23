#include "core/io/pose_model/sparse_camera_model_catalog.h"

#include <gtest/gtest.h>

namespace phase::core::io {

TEST(SparseCameraModelCatalogTest, ParameterCountFollowsTheCameraModelTable) {
  EXPECT_EQ(SparseCameraModelCatalog::ParameterCount(0), 3u);
  EXPECT_EQ(SparseCameraModelCatalog::ParameterCount(1), 4u);
  EXPECT_EQ(SparseCameraModelCatalog::ParameterCount(6), 12u);
  EXPECT_EQ(SparseCameraModelCatalog::ParameterCount(11), 16u);
  EXPECT_FALSE(SparseCameraModelCatalog::ParameterCount(12).has_value());
  EXPECT_FALSE(SparseCameraModelCatalog::ParameterCount(-1).has_value());
}

TEST(SparseCameraModelCatalogTest, OnlyModelsWithASparseCameraModelAreSupported) {
  EXPECT_TRUE(SparseCameraModelCatalog::IsSupported(0));
  EXPECT_TRUE(SparseCameraModelCatalog::IsSupported(6));
  EXPECT_TRUE(SparseCameraModelCatalog::IsSupported(8));
  EXPECT_TRUE(SparseCameraModelCatalog::IsSupported(9));
  EXPECT_FALSE(SparseCameraModelCatalog::IsSupported(7));
  EXPECT_FALSE(SparseCameraModelCatalog::IsSupported(10));
  EXPECT_FALSE(SparseCameraModelCatalog::IsSupported(-1));
}

TEST(SparseCameraModelCatalogTest, SupportedNamesMapToTheirIdsAndOthersToNothing) {
  EXPECT_EQ(SparseCameraModelCatalog::SupportedIdForName("SIMPLE_PINHOLE"), 0);
  EXPECT_EQ(SparseCameraModelCatalog::SupportedIdForName("OPENCV"), 4);
  EXPECT_EQ(SparseCameraModelCatalog::SupportedIdForName("RADIAL_FISHEYE"), 9);
  EXPECT_FALSE(SparseCameraModelCatalog::SupportedIdForName("FOV").has_value());
  EXPECT_FALSE(SparseCameraModelCatalog::SupportedIdForName("THIN_PRISM_FISHEYE").has_value());
  EXPECT_FALSE(SparseCameraModelCatalog::SupportedIdForName("pinhole").has_value());
}

}  // namespace phase::core::io
