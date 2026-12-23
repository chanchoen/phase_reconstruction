#include "domain/splat/gaussian_set_instance.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <vector>

#include "test_support/rasterization_test_support.h"

namespace phase::domain::splat {

static std::shared_ptr<const GaussianSet> ThreeGaussians() {
  GaussianSet gaussians = core::geometry::test_support::MakeEmptySet(0);
  for (int index = 0; index < 3; ++index) {
    core::geometry::test_support::AppendGaussian(
        &gaussians, Eigen::Vector3f(static_cast<float>(index), 0.0f, 0.0f), 0.1f, 0.9f,
        Eigen::Vector3f::Constant(0.5f));
  }
  return std::make_shared<const GaussianSet>(std::move(gaussians));
}

static std::shared_ptr<const std::vector<int>> Rows(std::vector<int> rows) {
  return std::make_shared<const std::vector<int>>(std::move(rows));
}

TEST(GaussianSetInstance, IsAViewOfItsSourceThroughAscendingRows) {
  const std::shared_ptr<const GaussianSet> source = ThreeGaussians();
  const GaussianSetInstance instance(source, Rows({0, 2}));
  EXPECT_TRUE(instance.IsValid());
  EXPECT_EQ(instance.size(), 2);
  EXPECT_EQ(instance.source(), source) << "the rows are not copied out of the source";
  EXPECT_TRUE(GaussianSetInstance(source, Rows({})).IsValid()) << "an empty view is a view";
}

TEST(GaussianSetInstance, AViewWithoutRowsOrWithoutASourceIsNotValid) {
  EXPECT_FALSE(GaussianSetInstance().IsValid());
  EXPECT_EQ(GaussianSetInstance().size(), 0);
  EXPECT_FALSE(GaussianSetInstance(ThreeGaussians(), nullptr).IsValid())
      << "a node whose rows are unknown gives a view without rows";
}

TEST(GaussianSetInstance, RefusesRowsThatAreNotAStrictlyAscendingSubsetOfTheSource) {
  const std::shared_ptr<const GaussianSet> source = ThreeGaussians();
  EXPECT_THROW(GaussianSetInstance(nullptr, Rows({0})), std::invalid_argument);
  EXPECT_THROW(GaussianSetInstance(source, Rows({2, 0})), std::invalid_argument) << "not ascending";
  EXPECT_THROW(GaussianSetInstance(source, Rows({1, 1})), std::invalid_argument) << "a row twice";
  EXPECT_THROW(GaussianSetInstance(source, Rows({0, 3})), std::invalid_argument)
      << "past the source";
  EXPECT_THROW(GaussianSetInstance(source, Rows({-1})), std::invalid_argument);
}

}  // namespace phase::domain::splat
