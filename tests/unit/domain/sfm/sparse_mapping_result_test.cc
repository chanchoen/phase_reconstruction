#include "domain/sfm/sparse_mapping_result.h"

#include <gtest/gtest.h>

namespace phase::domain::sfm {

TEST(SparseMappingResultTest, StartsWithoutAFailure) {
  const SparseMappingResult result;
  EXPECT_EQ(result.failure(), SparseMappingFailure::kNone);
  EXPECT_FALSE(result.is_stopped());
  EXPECT_EQ(result.input_image_count(), 0u);
  EXPECT_TRUE(result.stage_seconds().empty());
  EXPECT_EQ(result.reconstruction().ImageCount(), 0u);
}

TEST(SparseMappingResultTest, KeepsTheFieldsItIsGiven) {
  SparseMappingResult result;
  result.set_failure(SparseMappingFailure::kNoConnectedImages);
  result.set_is_stopped(true);
  result.set_input_image_count(12);
  result.reconstruction().set_image_names({"a.jpg", "b.jpg"});
  result.set_stage_seconds({{"tracks", 0.5}});
  EXPECT_EQ(result.failure(), SparseMappingFailure::kNoConnectedImages);
  EXPECT_TRUE(result.is_stopped());
  EXPECT_EQ(result.input_image_count(), 12u);
  EXPECT_EQ(result.reconstruction().image_names().size(), 2u);
  ASSERT_EQ(result.stage_seconds().size(), 1u);
  EXPECT_EQ(result.stage_seconds()[0].first, "tracks");
}

}  // namespace phase::domain::sfm
