#include "domain/frame/capture_set.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include "domain/geometry/geometry_object.h"

namespace phase::domain::frame {

TEST(CaptureSetTest, StartsEmptyAndValid) {
  const CaptureSet capture_set;
  EXPECT_EQ(capture_set.size(), 0);
  EXPECT_TRUE(capture_set.empty());
  EXPECT_TRUE(capture_set.IsValid());
}

TEST(CaptureSetTest, CountsItsViewsAndNeedsOneNamePerViewWhenNamed) {
  CaptureSet capture_set;
  capture_set.set_views(std::vector<OptimizationView>(2));
  EXPECT_EQ(capture_set.size(), 2);
  EXPECT_TRUE(capture_set.IsValid()) << "views without names";
  capture_set.image_names().push_back("a.jpg");
  EXPECT_FALSE(capture_set.IsValid()) << "one name for two views";
  capture_set.set_image_names({"a.jpg", "b.jpg"});
  EXPECT_TRUE(capture_set.IsValid());
  capture_set.views().pop_back();
  EXPECT_EQ(capture_set.size(), 1);
  EXPECT_FALSE(capture_set.IsValid());
}

TEST(CaptureSetTest, NeedsEveryPerViewListToMatchTheViews) {
  CaptureSet capture_set;
  capture_set.set_views(std::vector<OptimizationView>(2));
  capture_set.timestamps() = {0.0};
  EXPECT_FALSE(capture_set.IsValid());
  capture_set.timestamps() = {0.0, 0.5};
  capture_set.source_frame_indices() = {0, 15};
  capture_set.mask_sources().resize(2);
  EXPECT_TRUE(capture_set.IsValid());
  capture_set.set_frame_rate(-1.0);
  EXPECT_FALSE(capture_set.IsValid());
}

TEST(CaptureSetTest, NeedsOneModelImagePerViewWhenItKeepsAPoseModel) {
  CaptureSet capture_set;
  capture_set.set_views(std::vector<OptimizationView>(2));
  capture_set.model_images().resize(1);
  EXPECT_FALSE(capture_set.IsValid());
  capture_set.model_images().resize(2);
  capture_set.skipped_images().resize(3);
  EXPECT_TRUE(capture_set.IsValid()) << "skipped images are not views";
}

TEST(CaptureSetTest, IsAGeometryObject) {
  const std::shared_ptr<const geometry::GeometryObject> object = std::make_shared<CaptureSet>();
  EXPECT_NE(std::dynamic_pointer_cast<const CaptureSet>(object), nullptr);
}

}  // namespace phase::domain::frame
