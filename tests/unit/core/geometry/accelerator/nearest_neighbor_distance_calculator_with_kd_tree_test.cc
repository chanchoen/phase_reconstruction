#include "core/geometry/accelerator/nearest_neighbor_distance_calculator_with_kd_tree.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include "test_support/uniform_sampler.h"

namespace phase::core::geometry {

using ::phase::test_support::UniformSampler;

static Eigen::MatrixXf BruteForce(const Eigen::MatrixXf& points, int neighbor_count) {
  const Eigen::Index count = points.rows();
  const Eigen::Index columns = std::min<Eigen::Index>(neighbor_count, count - 1);
  Eigen::MatrixXf distances(count, columns);
  for (Eigen::Index query = 0; query < count; ++query) {
    const Eigen::Vector3d point = points.row(query).transpose().cast<double>();
    std::vector<double> squared;
    for (Eigen::Index other = 0; other < count; ++other) {
      if (other != query) {
        const Eigen::Vector3d offset = points.row(other).transpose().cast<double>() - point;
        squared.push_back(offset.squaredNorm());
      }
    }
    std::sort(squared.begin(), squared.end());
    for (Eigen::Index column = 0; column < columns; ++column) {
      distances(query, column) =
          static_cast<float>(std::sqrt(squared[static_cast<std::size_t>(column)]));
    }
  }
  return distances;
}

static void ExpectMatchesBruteForce(const Eigen::MatrixXf& points, int neighbor_count) {
  const Eigen::MatrixXf expected = BruteForce(points, neighbor_count);
  const Eigen::MatrixXf actual =
      *NearestNeighborDistanceCalculatorWithKdTree::Run(points, neighbor_count);
  ASSERT_EQ(actual.rows(), expected.rows());
  ASSERT_EQ(actual.cols(), expected.cols());
  for (Eigen::Index row = 0; row < expected.rows(); ++row) {
    for (Eigen::Index column = 0; column < expected.cols(); ++column) {
      ASSERT_EQ(actual(row, column), expected(row, column)) << row << ", " << column;
    }
  }
}

static Eigen::MatrixXf UniformCloud(Eigen::Index count, float half_extent, std::uint32_t seed) {
  UniformSampler sampler(seed);
  Eigen::MatrixXf points(count, 3);
  for (Eigen::Index row = 0; row < count; ++row) {
    for (int axis = 0; axis < 3; ++axis) {
      points(row, axis) = sampler.Sample(-half_extent, half_extent);
    }
  }
  return points;
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, UnitCubeCorners) {
  Eigen::MatrixXf corners(8, 3);
  for (int corner = 0; corner < 8; ++corner) {
    corners.row(corner) =
        Eigen::Vector3f(static_cast<float>(corner & 1), static_cast<float>((corner >> 1) & 1),
                        static_cast<float>((corner >> 2) & 1))
            .transpose();
  }
  const Eigen::MatrixXf three = *NearestNeighborDistanceCalculatorWithKdTree::Run(corners, 3);
  ASSERT_EQ(three.rows(), 8);
  ASSERT_EQ(three.cols(), 3);
  EXPECT_TRUE((three.array() == 1.0f).all());

  const Eigen::MatrixXf seven = *NearestNeighborDistanceCalculatorWithKdTree::Run(corners, 7);
  const float face_diagonal = static_cast<float>(std::sqrt(2.0));
  const float space_diagonal = static_cast<float>(std::sqrt(3.0));
  for (Eigen::Index row = 0; row < 8; ++row) {
    EXPECT_EQ(seven(row, 2), 1.0f);
    EXPECT_EQ(seven(row, 3), face_diagonal);
    EXPECT_EQ(seven(row, 5), face_diagonal);
    EXPECT_EQ(seven(row, 6), space_diagonal);
  }
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, RegularLatticeHasSpacingNeighbors) {
  const float spacing = 0.37f;
  Eigen::MatrixXf points(1000, 3);
  Eigen::Index row = 0;
  for (int z = 0; z < 10; ++z) {
    for (int y = 0; y < 10; ++y) {
      for (int x = 0; x < 10; ++x) {
        points.row(row++) =
            Eigen::Vector3f(static_cast<float>(x) * spacing, static_cast<float>(y) * spacing,
                            static_cast<float>(z) * spacing)
                .transpose();
      }
    }
  }
  const Eigen::MatrixXf distances = *NearestNeighborDistanceCalculatorWithKdTree::Run(points, 3);
  EXPECT_TRUE(distances.isApproxToConstant(spacing, 1e-5f));
  ExpectMatchesBruteForce(points, 3);
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, ClustersAcrossCellBoundaries) {
  Eigen::MatrixXf points(14, 3);
  points << -0.01f, 0.0f, 0.0f, 0.01f, 0.0f, 0.0f, 0.0f, 0.02f, 0.0f, 10.0f, 0.0f, 0.0f, 10.0f,
      0.0f, 0.03f, 10.0f, 0.04f, 0.0f, -20.0f, -20.0f, -20.0f, 20.0f, 20.0f, 20.0f, -20.0f, 20.0f,
      0.0f, 20.0f, -20.0f, 0.0f, 0.0f, 0.0f, 20.0f, 0.0f, 0.0f, -20.0f, 30.0f, 0.0f, 0.0f, -30.0f,
      0.0f, 0.0f;
  const Eigen::MatrixXf distances = *NearestNeighborDistanceCalculatorWithKdTree::Run(points, 2);
  EXPECT_FLOAT_EQ(distances(0, 0), 0.02f);
  EXPECT_FLOAT_EQ(distances(0, 1), static_cast<float>(std::sqrt(0.0005)));
  EXPECT_FLOAT_EQ(distances(3, 0), 0.03f);
  EXPECT_FLOAT_EQ(distances(3, 1), 0.04f);
  EXPECT_FLOAT_EQ(distances(4, 1), 0.05f);
  ExpectMatchesBruteForce(points, 3);
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, MatchesBruteForceOnRandomPoints) {
  ExpectMatchesBruteForce(UniformCloud(500, 2.0f, 20261014u), 3);
  ExpectMatchesBruteForce(UniformCloud(500, 2.0f, 7u), 1);
  ExpectMatchesBruteForce(UniformCloud(500, 2.0f, 8u), 10);
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, MatchesBruteForceOnDegenerateLayouts) {
  UniformSampler sampler(99u);
  Eigen::MatrixXf planar(400, 3);
  Eigen::MatrixXf collinear(300, 3);
  for (Eigen::Index row = 0; row < planar.rows(); ++row) {
    planar(row, 0) = sampler.Sample(-5.0f, 5.0f);
    planar(row, 1) = sampler.Sample(-5.0f, 5.0f);
    planar(row, 2) = 1.0f;
  }
  for (Eigen::Index row = 0; row < collinear.rows(); ++row) {
    const float t = sampler.Sample(-5.0f, 5.0f);
    collinear.row(row) = Eigen::Vector3f(t, 2.0f * t, -t).transpose();
  }
  ExpectMatchesBruteForce(planar, 3);
  ExpectMatchesBruteForce(collinear, 3);
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, MatchesBruteForceWithFarOutliers) {
  Eigen::MatrixXf points = UniformCloud(400, 1.0f, 5u);
  points.row(0) = Eigen::Vector3f(1e5f, 0.0f, 0.0f).transpose();
  points.row(1) = Eigen::Vector3f(-3e4f, 2e4f, 5e3f).transpose();
  points.row(2) = Eigen::Vector3f(1e5f, 1.0f, 0.0f).transpose();
  ExpectMatchesBruteForce(points, 3);
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, DuplicatesAreNeighborsAtZero) {
  Eigen::MatrixXf points(5, 3);
  points << 1.0f, 2.0f, 3.0f, 1.0f, 2.0f, 3.0f, 1.0f, 2.0f, 3.0f, 2.0f, 2.0f, 3.0f, 1.0f, 4.0f,
      3.0f;
  const Eigen::MatrixXf distances = *NearestNeighborDistanceCalculatorWithKdTree::Run(points, 3);
  EXPECT_EQ(distances(0, 0), 0.0f);
  EXPECT_EQ(distances(0, 1), 0.0f);
  EXPECT_EQ(distances(0, 2), 1.0f);
  EXPECT_EQ(distances(3, 0), 1.0f);
  ExpectMatchesBruteForce(points, 3);

  const Eigen::MatrixXf identical = Eigen::MatrixXf::Constant(6, 3, 0.5f);
  EXPECT_TRUE(
      (NearestNeighborDistanceCalculatorWithKdTree::Run(identical, 3)->array() == 0.0f).all());
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, SmallInputsShrinkTheColumnCount) {
  EXPECT_EQ(NearestNeighborDistanceCalculatorWithKdTree::Run(Eigen::MatrixXf(0, 3), 3)->size(), 0);
  EXPECT_EQ(NearestNeighborDistanceCalculatorWithKdTree::Run(Eigen::MatrixXf(0, 0), 3)->size(), 0);
  const Eigen::MatrixXf single =
      *NearestNeighborDistanceCalculatorWithKdTree::Run(Eigen::MatrixXf::Zero(1, 3), 3);
  EXPECT_EQ(single.rows(), 1);
  EXPECT_EQ(single.cols(), 0);

  Eigen::MatrixXf pair(2, 3);
  pair << 0.0f, 0.0f, 0.0f, 3.0f, 4.0f, 0.0f;
  const Eigen::MatrixXf pair_distances = *NearestNeighborDistanceCalculatorWithKdTree::Run(pair, 3);
  ASSERT_EQ(pair_distances.cols(), 1);
  EXPECT_EQ(pair_distances(0, 0), 5.0f);
  EXPECT_EQ(pair_distances(1, 0), 5.0f);
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, InvalidInputsGiveNoDistances) {
  EXPECT_EQ(NearestNeighborDistanceCalculatorWithKdTree::Run(Eigen::MatrixXf::Zero(4, 3), 0),
            nullptr);
  EXPECT_EQ(NearestNeighborDistanceCalculatorWithKdTree::Run(Eigen::MatrixXf::Zero(4, 2), 3),
            nullptr);
  Eigen::MatrixXf non_finite = Eigen::MatrixXf::Zero(4, 3);
  non_finite(2, 1) = std::numeric_limits<float>::quiet_NaN();
  EXPECT_EQ(NearestNeighborDistanceCalculatorWithKdTree::Run(non_finite, 3), nullptr);
}

TEST(NearestNeighborDistanceCalculatorWithKdTree, RepeatedRunsAreBitIdentical) {
  const Eigen::MatrixXf points = UniformCloud(20000, 3.0f, 31u);
  const Eigen::MatrixXf first = *NearestNeighborDistanceCalculatorWithKdTree::Run(points, 8);
  ASSERT_EQ(first.rows(), 20000);
  ASSERT_EQ(first.cols(), 8);
  for (int repetition = 0; repetition < 3; ++repetition) {
    const Eigen::MatrixXf again = *NearestNeighborDistanceCalculatorWithKdTree::Run(points, 8);
    EXPECT_TRUE((first.array() == again.array()).all()) << "repetition " << repetition;
  }
}

}  // namespace phase::core::geometry
