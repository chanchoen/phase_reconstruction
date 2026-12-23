#include "core/geometry/sampling/point_budget_selector_with_voxel_hash.h"

#include <gtest/gtest.h>

#include <vector>

namespace phase::core::geometry {

static Eigen::MatrixXf PointsInCells(const std::vector<int>& points_per_cell, float cell_size) {
  Eigen::Index total = 0;
  for (const int count : points_per_cell) {
    total += count;
  }
  Eigen::MatrixXf points(total, 3);
  Eigen::Index row = 0;
  for (std::size_t cell = 0; cell < points_per_cell.size(); ++cell) {
    for (int index = 0; index < points_per_cell[cell]; ++index) {
      points.row(row++) = Eigen::RowVector3f(
          (static_cast<float>(cell) + 0.25f +
           0.5f * static_cast<float>(index) / static_cast<float>(points_per_cell[cell])) *
              cell_size,
          0.5f * cell_size, 0.5f * cell_size);
    }
  }
  return points;
}

TEST(PointBudgetSelectorWithVoxelHashTest, KeepsTheFirstCandidateOfEveryFreeVoxel) {
  const Eigen::MatrixXf candidates = PointsInCells({4, 4, 4}, 1.0f);
  Eigen::MatrixXf fixed(1, 3);
  fixed << 1.5f, 0.5f, 0.5f;
  const PointBudgetSelection selection =
      PointBudgetSelectorWithVoxelHash::Run(fixed, candidates, 100, 1.0f);
  EXPECT_EQ(selection.rows(), (std::vector<Eigen::Index>{0, 8}));
  EXPECT_FLOAT_EQ(selection.voxel_size(), 1.0f);
}

TEST(PointBudgetSelectorWithVoxelHashTest, DropsAVoxelFarLessFilledThanTheUsualOne) {
  const Eigen::MatrixXf candidates = PointsInCells({8, 8, 1, 8}, 1.0f);
  const PointBudgetSelection selection =
      PointBudgetSelectorWithVoxelHash::Run(Eigen::MatrixXf(0, 3), candidates, 100, 1.0f);
  EXPECT_EQ(selection.rows(), (std::vector<Eigen::Index>{0, 8, 17}));
}

TEST(PointBudgetSelectorWithVoxelHashTest, GrowsTheVoxelUntilThePointsFitTheBudget) {
  const Eigen::MatrixXf candidates = PointsInCells(std::vector<int>(64, 4), 1.0f);
  const PointBudgetSelection selection =
      PointBudgetSelectorWithVoxelHash::Run(Eigen::MatrixXf(0, 3), candidates, 10, 1.0f);
  EXPECT_LE(selection.rows().size(), 10u);
  EXPECT_GE(selection.rows().size(), 5u);
  EXPECT_GT(selection.voxel_size(), 1.0f);
  EXPECT_LE(selection.voxel_size(), PointBudgetSelectorWithVoxelHash::kVoxelGrowthLimit_);
}

TEST(PointBudgetSelectorWithVoxelHashTest, GivesNothingWhenTheFixedPointsFillTheBudget) {
  const Eigen::MatrixXf candidates = PointsInCells({4, 4}, 1.0f);
  const Eigen::MatrixXf fixed = Eigen::MatrixXf::Constant(5, 3, 9.5f);
  EXPECT_TRUE(PointBudgetSelectorWithVoxelHash::Run(fixed, candidates, 5, 1.0f).rows().empty());
  EXPECT_TRUE(PointBudgetSelectorWithVoxelHash::Run(Eigen::MatrixXf(0, 3), candidates, 5, 0.0f)
                  .rows()
                  .empty());
}

}  // namespace phase::core::geometry
