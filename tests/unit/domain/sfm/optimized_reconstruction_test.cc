#include "domain/sfm/optimized_reconstruction.h"

#include <gtest/gtest.h>

namespace phase::domain::sfm {

TEST(OptimizedReconstructionTest, StartsEmptyAndNotStopped) {
  const OptimizedReconstruction optimized;
  EXPECT_EQ(optimized.reconstruction().ImageCount(), 0u);
  EXPECT_EQ(optimized.iteration_count(), 0u);
  EXPECT_EQ(optimized.linear_iteration_count(), 0u);
  EXPECT_EQ(optimized.initial_cost(), 0.0);
  EXPECT_EQ(optimized.final_cost(), 0.0);
  EXPECT_FALSE(optimized.is_stopped());
}

TEST(OptimizedReconstructionTest, KeepsTheFieldsItIsGiven) {
  OptimizedReconstruction optimized;
  optimized.reconstruction().set_image_names({"a.jpg"});
  optimized.set_iteration_count(3);
  optimized.set_linear_iteration_count(40);
  optimized.set_initial_cost(2.5);
  optimized.set_final_cost(0.5);
  optimized.set_is_stopped(true);
  EXPECT_EQ(optimized.reconstruction().image_names().size(), 1u);
  EXPECT_EQ(optimized.iteration_count(), 3u);
  EXPECT_EQ(optimized.linear_iteration_count(), 40u);
  EXPECT_EQ(optimized.initial_cost(), 2.5);
  EXPECT_EQ(optimized.final_cost(), 0.5);
  EXPECT_TRUE(optimized.is_stopped());
}

}  // namespace phase::domain::sfm
