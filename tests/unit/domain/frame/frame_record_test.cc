#include "domain/frame/frame_record.h"

#include <gtest/gtest.h>

#include <limits>

namespace phase::domain::frame {

TEST(FrameRecordTest, StartsAtTheFirstFrameFullyDifferentFromTheKeyframe) {
  const FrameRecord record;
  EXPECT_EQ(record.index(), 0);
  EXPECT_DOUBLE_EQ(record.timestamp(), 0.0);
  EXPECT_FLOAT_EQ(record.sharpness(), 0.0f);
  EXPECT_FLOAT_EQ(record.difference_to_keyframe(), 1.0f);
  EXPECT_TRUE(record.IsValid());
}

TEST(FrameRecordTest, KeepsTheFieldsItIsGiven) {
  FrameRecord record;
  record.set_index(40);
  record.set_timestamp(1.25);
  record.set_sharpness(3.0f);
  record.set_difference_to_keyframe(0.5f);
  EXPECT_EQ(record.index(), 40);
  EXPECT_DOUBLE_EQ(record.timestamp(), 1.25);
  EXPECT_FLOAT_EQ(record.sharpness(), 3.0f);
  EXPECT_FLOAT_EQ(record.difference_to_keyframe(), 0.5f);
}

TEST(FrameRecordTest, RejectsNegativeIndexAndNonFiniteMeasures) {
  FrameRecord record;
  record.set_index(-1);
  EXPECT_FALSE(record.IsValid());
  record = FrameRecord();
  record.set_sharpness(std::numeric_limits<float>::quiet_NaN());
  EXPECT_FALSE(record.IsValid());
  record = FrameRecord();
  record.set_difference_to_keyframe(-0.5f);
  EXPECT_FALSE(record.IsValid());
}

}  // namespace phase::domain::frame
