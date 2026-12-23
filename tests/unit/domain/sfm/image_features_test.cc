#include "domain/sfm/image_features.h"

#include <gtest/gtest.h>

namespace phase::domain::sfm {

TEST(ImageFeaturesTest, StartsEmptyAndValid) {
  const ImageFeatures features;
  EXPECT_TRUE(features.IsValid());
  EXPECT_EQ(features.FeatureCount(), 0u);
  EXPECT_EQ(features.descriptors().cols(), ImageFeatures::kDescriptorSize_);
}

TEST(ImageFeaturesTest, IsInvalidWhenDescriptorsDoNotMatchKeypoints) {
  ImageFeatures features;
  features.keypoints().setZero(3, 4);
  EXPECT_FALSE(features.IsValid());
  features.descriptors().setZero(3, ImageFeatures::kDescriptorSize_);
  EXPECT_TRUE(features.IsValid());
  EXPECT_EQ(features.FeatureCount(), 3u);
}

TEST(ImageFeaturesTest, KeepsTheFieldsItIsGiven) {
  ImageFeatures::Keypoints keypoints(1, 4);
  keypoints << 1.5f, 2.5f, 3.0f, 0.25f;
  ImageFeatures::Descriptors descriptors =
      ImageFeatures::Descriptors::Constant(1, ImageFeatures::kDescriptorSize_, 7);
  ImageFeatures features;
  features.set_keypoints(keypoints);
  features.set_descriptors(descriptors);
  EXPECT_EQ(features.keypoints()(0, ImageFeatures::kPositionYColumn_), 2.5f);
  EXPECT_EQ(features.keypoints()(0, ImageFeatures::kScaleColumn_), 3.0f);
  EXPECT_EQ(features.descriptors()(0, 127), 7);
}

}  // namespace phase::domain::sfm
