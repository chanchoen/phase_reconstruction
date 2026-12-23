#include "core/geometry/splatting/gaussian_ray_depth_calculator.h"

#include <gtest/gtest.h>

#include <limits>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/gaussian_ray_index_generator.h"
#include "domain/splat/gaussian_set.h"
#include "test_support/sphere_gaussian_set_fixture.h"

namespace phase::core::geometry {

static Eigen::MatrixXf RaysAlong(const std::vector<Eigen::Vector3f>& directions) {
  Eigen::MatrixXf rays(static_cast<Eigen::Index>(directions.size()), 3);
  for (Eigen::Index row = 0; row < rays.rows(); ++row) {
    rays.row(row) = directions[static_cast<std::size_t>(row)].transpose();
  }
  return rays;
}

static float DepthAlongZ(const domain::splat::GaussianSet& gaussians, float max_distance) {
  const GaussianRayIndex index = GaussianRayIndexGenerator::Run({&gaussians});
  return GaussianRayDepthCalculator::Run(index, Eigen::Vector3f::Zero(),
                                         RaysAlong({Eigen::Vector3f::UnitZ()}), max_distance)(0);
}

TEST(GaussianRayDepthCalculatorTest, AnOpaqueSphereOnTheRayStopsItAtItsCentre) {
  const domain::splat::GaussianSet gaussians = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(0.0f, 0.0f, 5.0f)}, {0.1f}, {0.99f});
  EXPECT_NEAR(DepthAlongZ(gaussians, 100.0f), 5.0f, 2e-3f)
      << "half the light is gone just past the centre of an almost opaque sphere";
}

TEST(GaussianRayDepthCalculatorTest, TheNearerOfTwoOpaqueSpheresWins) {
  const domain::splat::GaussianSet gaussians = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(0.0f, 0.0f, 6.0f), Eigen::Vector3f(0.0f, 0.0f, 3.0f)}, {0.1f, 0.1f},
      {0.99f, 0.99f});
  EXPECT_NEAR(DepthAlongZ(gaussians, 100.0f), 3.0f, 2e-3f);
}

TEST(GaussianRayDepthCalculatorTest, TranslucentSpheresStopTheRayWhereHalfTheLightIsGone) {
  const domain::splat::GaussianSet gaussians = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(0.0f, 0.0f, 2.0f), Eigen::Vector3f(0.0f, 0.0f, 4.0f),
       Eigen::Vector3f(0.0f, 0.0f, 6.0f)},
      {0.1f, 0.1f, 0.1f}, {0.3f, 0.3f, 0.3f});
  EXPECT_NEAR(DepthAlongZ(gaussians, 100.0f), 4.0f + 1.6684f * 0.1f, 2e-3f)
      << "0.7 of the light passes the first; the second takes it below half 1.67 of its spreads "
         "past its centre";
}

TEST(GaussianRayDepthCalculatorTest, TheDepthChangesWithoutJumpsAcrossASphere) {
  const domain::splat::GaussianSet gaussians = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(0.0f, 0.0f, 5.0f)}, {0.5f}, {0.99f});
  const GaussianRayIndex index = GaussianRayIndexGenerator::Run({&gaussians});
  std::vector<Eigen::Vector3f> directions;
  for (int step = 0; step <= 8; ++step) {
    directions.emplace_back(0.01f * static_cast<float>(step), 0.0f, 1.0f);
  }
  const Eigen::VectorXf depths = GaussianRayDepthCalculator::Run(index, Eigen::Vector3f::Zero(),
                                                                 RaysAlong(directions), 100.0f);
  for (Eigen::Index ray = 1; ray < depths.size(); ++ray) {
    ASSERT_GT(depths(ray), 0.0f);
    EXPECT_GT(depths(ray), depths(ray - 1)) << "a ray further from the centre meets less of it";
    EXPECT_LT(depths(ray) - depths(ray - 1), 0.1f) << "neighbouring rays see neighbouring depths";
  }
}

TEST(GaussianRayDepthCalculatorTest, RaysThatMissOrEndBeforeTheSphereReturnNothing) {
  const domain::splat::GaussianSet gaussians = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(0.0f, 0.0f, 5.0f), Eigen::Vector3f(1.0f, 0.0f, 9.0f)}, {0.1f, 0.1f},
      {0.99f, 0.99f});
  const GaussianRayIndex index = GaussianRayIndexGenerator::Run({&gaussians});
  const Eigen::VectorXf depths = GaussianRayDepthCalculator::Run(
      index, Eigen::Vector3f::Zero(),
      RaysAlong({Eigen::Vector3f::UnitX(), -Eigen::Vector3f::UnitZ(),
                 Eigen::Vector3f(0.11f, 0.0f, 1.0f)}),
      100.0f);
  EXPECT_EQ(depths(0), 0.0f) << "nothing lies along x";
  EXPECT_EQ(depths(1), 0.0f) << "the sphere is behind the origin";
  EXPECT_NEAR(depths(2), Eigen::Vector3f(1.0f, 0.0f, 9.0f).norm(), 1e-2f)
      << "a slanted ray passes beside the first sphere and meets the second";
  EXPECT_EQ(DepthAlongZ(gaussians, 4.0f), 0.0f) << "the sphere lies past the ray's range";
}

TEST(GaussianRayDepthCalculatorTest, KeepsTheOrderOfGaussiansIndexedAtDifferentLevels) {
  std::vector<Eigen::Vector3f> centers;
  std::vector<float> scales;
  std::vector<float> opacities;
  for (int far = 0; far < 5; ++far) {
    centers.emplace_back(50.0f + static_cast<float>(far), 0.0f, 0.0f);
    scales.push_back(0.05f);
    opacities.push_back(0.9f);
  }
  centers.emplace_back(0.0f, 0.0f, 12.0f);
  scales.push_back(2.0f);
  opacities.push_back(0.99f);
  centers.emplace_back(0.0f, 0.0f, 8.0f);
  scales.push_back(0.05f);
  opacities.push_back(0.99f);
  const domain::splat::GaussianSet behind =
      test_support::SphereGaussianSetFixture::Run(centers, scales, opacities);
  EXPECT_NEAR(DepthAlongZ(behind, 100.0f), 8.0f, 2e-3f)
      << "the small sphere stands before the large one";
  centers.back() = Eigen::Vector3f(0.0f, 0.0f, 16.0f);
  const domain::splat::GaussianSet before =
      test_support::SphereGaussianSetFixture::Run(centers, scales, opacities);
  EXPECT_NEAR(DepthAlongZ(before, 100.0f), 12.0f, 0.05f)
      << "the large sphere stands before the small one";
  const GaussianRayIndex index = GaussianRayIndexGenerator::Run({&before});
  ASSERT_GE(index.levels().size(), 2u) << "the spheres sit at different levels";
}

TEST(GaussianRayDepthCalculatorTest, AnUnboundedRangeEndsAtTheIndexBounds) {
  const domain::splat::GaussianSet gaussians = test_support::SphereGaussianSetFixture::Run(
      {Eigen::Vector3f(0.0f, 0.0f, 5.0f)}, {0.1f}, {0.99f});
  EXPECT_NEAR(DepthAlongZ(gaussians, std::numeric_limits<float>::infinity()), 5.0f, 2e-3f);
  const GaussianRayIndex index = GaussianRayIndexGenerator::Run({&gaussians});
  EXPECT_EQ(GaussianRayDepthCalculator::Run(index, Eigen::Vector3f::Zero(),
                                            RaysAlong({Eigen::Vector3f::UnitX()}),
                                            std::numeric_limits<float>::infinity())(0),
            0.0f);
}

}  // namespace phase::core::geometry
