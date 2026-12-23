#include "core/geometry/filtering/gaussian_set_row_selector.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <vector>

#include "domain/geometry/region_of_interest.h"
#include "domain/splat/gaussian_set.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

static domain::splat::GaussianSet RowOfGaussians(int count, float start) {
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(1);
  for (int index = 0; index < count; ++index) {
    test_support::AppendGaussian(
        &gaussians, Eigen::Vector3f(start + static_cast<float>(index), 0.0f, 0.0f),
        0.1f + 0.01f * static_cast<float>(index), 0.5f, Eigen::Vector3f::Constant(0.5f));
    gaussians.sh_coefficients()(index, 3) = static_cast<float>(index);
  }
  return gaussians;
}

TEST(GaussianSetRowSelector, SelectsRowsInTheGivenOrderWithEveryParameter) {
  const domain::splat::GaussianSet gaussians = RowOfGaussians(4, 0.0f);
  const domain::splat::GaussianSet selected = GaussianSetRowSelector::Select(gaussians, {3, 1, 1});
  ASSERT_TRUE(selected.IsValid());
  EXPECT_EQ(selected.sh_degree(), 1);
  ASSERT_EQ(selected.size(), 3);
  EXPECT_EQ(selected.positions().row(0), gaussians.positions().row(3));
  EXPECT_EQ(selected.positions().row(1), gaussians.positions().row(1));
  EXPECT_EQ(selected.positions().row(2), gaussians.positions().row(1));
  EXPECT_EQ(selected.log_scales().row(0), gaussians.log_scales().row(3));
  EXPECT_EQ(selected.rotations().row(0), gaussians.rotations().row(3));
  EXPECT_EQ(selected.logit_opacities()(0), gaussians.logit_opacities()(3));
  EXPECT_EQ(selected.sh_coefficients().row(0), gaussians.sh_coefficients().row(3));
  EXPECT_EQ(GaussianSetRowSelector::Select(gaussians, {}).size(), 0);
}

TEST(GaussianSetRowSelector, RejectsOutOfRangeRowsAndMalformedSets) {
  const domain::splat::GaussianSet gaussians = RowOfGaussians(2, 0.0f);
  EXPECT_THROW(GaussianSetRowSelector::Select(gaussians, {2}), std::invalid_argument);
  EXPECT_THROW(GaussianSetRowSelector::Select(gaussians, {-1}), std::invalid_argument);
  domain::splat::GaussianSet malformed = gaussians;
  malformed.logit_opacities().resize(1);
  EXPECT_THROW(GaussianSetRowSelector::Select(malformed, {0}), std::invalid_argument);
}

TEST(GaussianSetRowSelector, FindsTheRowsInsideOrOutsideARegion) {
  const domain::splat::GaussianSet gaussians = RowOfGaussians(5, 0.0f);
  domain::geometry::RegionOfInterest region;
  region.set_center(Eigen::Vector3f(1.5f, 0.0f, 0.0f));
  region.set_half_extents(Eigen::Vector3f(1.0f, 1.0f, 1.0f));
  EXPECT_EQ(GaussianSetRowSelector::RowsInsideRegion(gaussians, region),
            (std::vector<Eigen::Index>{1, 2}));
  EXPECT_EQ(GaussianSetRowSelector::RowsOutsideRegion(gaussians, region),
            (std::vector<Eigen::Index>{0, 3, 4}));
  region.set_shape(domain::geometry::RegionOfInterest::Shape::kSphere);
  region.set_center(Eigen::Vector3f(4.0f, 0.0f, 0.0f));
  region.set_radius(1.0f);
  EXPECT_EQ(GaussianSetRowSelector::RowsInsideRegion(gaussians, region),
            (std::vector<Eigen::Index>{3, 4}));
}

TEST(GaussianSetRowSelector, ConcatenatesSetsInOrder) {
  const domain::splat::GaussianSet first = RowOfGaussians(2, 0.0f);
  const domain::splat::GaussianSet second = RowOfGaussians(3, 10.0f);
  const domain::splat::GaussianSet merged = GaussianSetRowSelector::Concatenate({&first, &second});
  ASSERT_TRUE(merged.IsValid());
  ASSERT_EQ(merged.size(), 5);
  EXPECT_EQ(merged.sh_degree(), 1);
  EXPECT_EQ(merged.positions().topRows(2), first.positions());
  EXPECT_EQ(merged.positions().bottomRows(3), second.positions());
  EXPECT_EQ(merged.sh_coefficients().bottomRows(3), second.sh_coefficients());
  EXPECT_EQ(merged.logit_opacities().tail(3), second.logit_opacities());
}

TEST(GaussianSetRowSelector, RefusesToConcatenateNothingMalformedOrMixedDegrees) {
  const domain::splat::GaussianSet first = RowOfGaussians(2, 0.0f);
  EXPECT_THROW(GaussianSetRowSelector::Concatenate({}), std::invalid_argument);
  EXPECT_THROW(GaussianSetRowSelector::Concatenate({&first, nullptr}), std::invalid_argument);
  domain::splat::GaussianSet other_degree = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&other_degree, Eigen::Vector3f::Zero(), 0.1f, 0.5f,
                               Eigen::Vector3f::Constant(0.5f));
  EXPECT_THROW(GaussianSetRowSelector::Concatenate({&first, &other_degree}), std::invalid_argument);
}

TEST(GaussianSetRowSelector, SharesTheWholeSetOrCopiesTheNamedRowsOut) {
  const std::shared_ptr<const domain::splat::GaussianSet> gaussians =
      std::make_shared<const domain::splat::GaussianSet>(RowOfGaussians(4, 0.0f));
  EXPECT_EQ(GaussianSetRowSelector::SelectShared(gaussians, nullptr), gaussians);
  const std::shared_ptr<const domain::splat::GaussianSet> rows =
      GaussianSetRowSelector::SelectShared(
          gaussians, std::make_shared<const std::vector<int>>(std::vector<int>{1, 3}));
  ASSERT_EQ(rows->size(), 2);
  EXPECT_EQ(rows->positions().row(1), gaussians->positions().row(3));
  EXPECT_EQ(GaussianSetRowSelector::SelectShared(nullptr, nullptr), nullptr);
}

}  // namespace phase::core::geometry
