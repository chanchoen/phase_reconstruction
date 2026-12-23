#include "domain/frame/rendered_image.h"

#include <gtest/gtest.h>

namespace phase::domain::frame {

class RenderedImageTest : public ::testing::Test {
 protected:
  static RenderedImage Filled(Eigen::Index rows, Eigen::Index cols) {
    RenderedImage image;
    image.set_red(Eigen::MatrixXf::Zero(rows, cols));
    image.set_green(Eigen::MatrixXf::Zero(rows, cols));
    image.set_blue(Eigen::MatrixXf::Zero(rows, cols));
    return image;
  }

  static constexpr Eigen::Index kRows_ = 4;
  static constexpr Eigen::Index kCols_ = 3;
};

TEST_F(RenderedImageTest, StartsWithEmptyPlanes) {
  const RenderedImage image;
  EXPECT_EQ(image.red().size(), 0);
  EXPECT_EQ(image.green().size(), 0);
  EXPECT_EQ(image.blue().size(), 0);
  EXPECT_EQ(image.alpha().size(), 0);
  EXPECT_TRUE(image.IsValid());
}

TEST_F(RenderedImageTest, KeepsAndEditsThePlanesItIsGiven) {
  RenderedImage image;
  image.set_red(Eigen::MatrixXf::Constant(kRows_, kCols_, 0.1f));
  image.set_green(Eigen::MatrixXf::Constant(kRows_, kCols_, 0.2f));
  image.set_blue(Eigen::MatrixXf::Constant(kRows_, kCols_, 0.3f));
  image.set_alpha(Eigen::MatrixXf::Constant(kRows_, kCols_, 0.4f));
  EXPECT_EQ(image.red(), Eigen::MatrixXf::Constant(kRows_, kCols_, 0.1f));
  EXPECT_EQ(image.green(), Eigen::MatrixXf::Constant(kRows_, kCols_, 0.2f));
  EXPECT_EQ(image.blue(), Eigen::MatrixXf::Constant(kRows_, kCols_, 0.3f));
  EXPECT_EQ(image.alpha(), Eigen::MatrixXf::Constant(kRows_, kCols_, 0.4f));
  image.red()(0, 0) = 1.0f;
  EXPECT_FLOAT_EQ(image.red()(0, 0), 1.0f);
}

TEST_F(RenderedImageTest, IsValidWhenEveryPlaneHasTheRedShape) {
  RenderedImage image = Filled(kRows_, kCols_);
  EXPECT_TRUE(image.IsValid());
  image.set_alpha(Eigen::MatrixXf::Zero(kRows_, kCols_));
  EXPECT_TRUE(image.IsValid());
  image.set_alpha(Eigen::MatrixXf::Zero(kRows_, kCols_ + 1));
  EXPECT_FALSE(image.IsValid());
}

TEST_F(RenderedImageTest, IsComparableToANonEmptyImageOfTheSameColorShape) {
  const RenderedImage image = Filled(kRows_, kCols_);
  EXPECT_TRUE(image.IsComparableTo(Filled(kRows_, kCols_)));
  EXPECT_FALSE(image.IsComparableTo(Filled(kRows_, kCols_ + 1)));
  EXPECT_FALSE(Filled(0, 0).IsComparableTo(Filled(0, 0)));
  RenderedImage uneven = Filled(kRows_, kCols_);
  uneven.set_blue(Eigen::MatrixXf::Zero(kRows_ + 1, kCols_));
  EXPECT_FALSE(image.IsComparableTo(uneven));
  EXPECT_FALSE(uneven.IsComparableTo(image));
}

}  // namespace phase::domain::frame
