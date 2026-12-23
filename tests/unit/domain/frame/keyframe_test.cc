#include "domain/frame/keyframe.h"

#include <gtest/gtest.h>

#include <limits>
#include <memory>

namespace phase::domain::frame {

TEST(KeyframeTest, StartsWithADefaultRecordAndNoImage) {
  const Keyframe keyframe;
  EXPECT_EQ(keyframe.record().index(), 0);
  EXPECT_EQ(keyframe.image_source(), nullptr);
}

TEST(KeyframeTest, KeepsTheFieldsItIsGiven) {
  FrameRecord record;
  record.set_index(3);
  Keyframe keyframe;
  keyframe.set_record(record);
  const std::shared_ptr<const ViewImageSource> source = std::make_shared<const ViewImageSource>();
  keyframe.set_image_source(source);
  EXPECT_EQ(keyframe.record().index(), 3);
  EXPECT_EQ(keyframe.image_source(), source);
}

TEST(KeyframeTest, NeedsAValidRecordAndAnImage) {
  Keyframe keyframe;
  EXPECT_FALSE(keyframe.IsValid());
  keyframe.set_image_source(std::make_shared<const ViewImageSource>());
  EXPECT_TRUE(keyframe.IsValid());
  keyframe.record().set_timestamp(std::numeric_limits<double>::infinity());
  EXPECT_FALSE(keyframe.IsValid());
}

TEST(KeyframeTest, AnInvalidRecordInvalidatesTheKeyframe) {
  Keyframe keyframe;
  keyframe.set_image_source(std::make_shared<const ViewImageSource>());
  keyframe.record().set_index(-1);
  EXPECT_FALSE(keyframe.IsValid());
}

}  // namespace phase::domain::frame
