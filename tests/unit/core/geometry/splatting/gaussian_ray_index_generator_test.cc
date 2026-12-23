#include "core/geometry/splatting/gaussian_ray_index_generator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <set>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/gaussian_set.h"
#include "test_support/sphere_gaussian_set_fixture.h"

namespace phase::core::geometry {

static std::set<std::uint32_t> GaussiansIn(const GaussianRayIndex::CellMap& cells) {
  std::set<std::uint32_t> gaussians;
  for (const auto& cell : cells) {
    gaussians.insert(cell.second.begin(), cell.second.end());
  }
  return gaussians;
}

TEST(GaussianRayIndexGeneratorTest, PutsSmallGaussiansLowAndLargeOnesHigh) {
  const domain::splat::GaussianSet gaussians = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(0.0f, 0.0f, 0.0f), Eigen::Vector3f(1.0f, 0.0f, 0.0f),
       Eigen::Vector3f(2.0f, 0.0f, 0.0f), Eigen::Vector3f(0.0f, 5.0f, 0.0f)},
      {0.01f, 0.01f, 0.01f, 1.0f}, {0.9f, 0.9f, 0.9f, 0.9f});
  const GaussianRayIndex index = GaussianRayIndexGenerator::Run({&gaussians});
  ASSERT_FALSE(index.IsEmpty());
  EXPECT_EQ(index.means().rows(), 4);
  ASSERT_GE(index.levels().size(), 2u);
  EXPECT_EQ(GaussiansIn(index.levels().front()), (std::set<std::uint32_t>{0u, 1u, 2u}))
      << "the three small spheres fit a few base cells each";
  std::size_t higher = 0;
  for (std::size_t level = 1; level < index.levels().size(); ++level) {
    higher += index.levels()[level].empty() ? 0u : 1u;
  }
  EXPECT_EQ(higher, 1u) << "the large sphere lives in one higher level";
  for (std::size_t level = 1; level < index.cell_sizes().size(); ++level) {
    EXPECT_FLOAT_EQ(index.cell_sizes()[level],
                    index.cell_sizes()[level - 1] * GaussianRayIndexGenerator::kLevelGrowth_);
  }
  EXPECT_LT(index.low().y(), 5.0f - 2.0f) << "the bounds hold the large sphere's reach";
  EXPECT_GT(index.high().y(), 5.0f + 2.0f);
}

TEST(GaussianRayIndexGeneratorTest, LeavesOutGaussiansTooFaintToStopARay) {
  const domain::splat::GaussianSet gaussians = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(0.0f, 0.0f, 0.0f), Eigen::Vector3f(1.0f, 0.0f, 0.0f)}, {0.1f, 0.1f},
      {0.5f, 0.001f});
  const GaussianRayIndex index = GaussianRayIndexGenerator::Run({&gaussians});
  ASSERT_EQ(index.opacities().size(), 1);
  EXPECT_NEAR(index.opacities()(0), 0.5f, 1e-5f);
  EXPECT_TRUE(index.means().row(0).isZero());
}

TEST(GaussianRayIndexGeneratorTest, JoinsThePartsAndKeepsTheInverseCovariance) {
  const domain::splat::GaussianSet first = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(0.0f, 0.0f, 0.0f)}, {0.5f}, {0.8f});
  const domain::splat::GaussianSet second = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(3.0f, 0.0f, 0.0f)}, {0.25f}, {0.8f});
  const GaussianRayIndex index = GaussianRayIndexGenerator::Run({&first, &second});
  ASSERT_EQ(index.means().rows(), 2);
  EXPECT_FLOAT_EQ(index.means()(1, 0), 3.0f);
  EXPECT_NEAR(index.inverse_covariances()(0, 0), 4.0f, 1e-3f);
  EXPECT_NEAR(index.inverse_covariances()(1, 3), 16.0f, 1e-2f);
  EXPECT_NEAR(index.inverse_covariances()(1, 1), 0.0f, 1e-5f);
}

TEST(GaussianRayIndexGeneratorTest, NoPartsGiveAnEmptyIndex) {
  EXPECT_TRUE(GaussianRayIndexGenerator::Run({}).IsEmpty());
}

}  // namespace phase::core::geometry
