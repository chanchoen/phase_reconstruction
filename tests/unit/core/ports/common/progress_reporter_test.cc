#include "core/ports/common/progress_reporter.h"

#include <gtest/gtest.h>

#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

#include "test_support/recording_progress_reporter.h"

namespace phase::core::ports {

using ::phase::test_support::RecordingProgressReporter;

TEST(ProgressReporter, SubReporterMapsIntoItsRange) {
  const std::shared_ptr<RecordingProgressReporter> parent =
      std::make_shared<RecordingProgressReporter>();
  const std::shared_ptr<ProgressReporter> sub = parent->GenerateSubReporter(0.2f, 0.6f);
  sub->Report(0.0f);
  sub->Report(0.5f);
  sub->Report(1.0f);
  ASSERT_EQ(parent->fractions().size(), 3u);
  EXPECT_FLOAT_EQ(parent->fractions()[0], 0.2f);
  EXPECT_FLOAT_EQ(parent->fractions()[1], 0.4f);
  EXPECT_FLOAT_EQ(parent->fractions()[2], 0.6f);
}

TEST(ProgressReporter, SubReporterClampsOutOfRangeFractions) {
  const std::shared_ptr<RecordingProgressReporter> parent =
      std::make_shared<RecordingProgressReporter>();
  const std::shared_ptr<ProgressReporter> sub = parent->GenerateSubReporter(0.25f, 0.75f);
  sub->Report(-1.0f);
  sub->Report(3.0f);
  ASSERT_EQ(parent->fractions().size(), 2u);
  EXPECT_EQ(parent->fractions()[0], 0.25f);
  EXPECT_EQ(parent->fractions()[1], 0.75f);
}

TEST(ProgressReporter, NestedSubReportersCompose) {
  const std::shared_ptr<RecordingProgressReporter> parent =
      std::make_shared<RecordingProgressReporter>();
  const std::shared_ptr<ProgressReporter> second_half = parent->GenerateSubReporter(0.5f, 1.0f);
  const std::shared_ptr<ProgressReporter> first_quarter_of_second_half =
      second_half->GenerateSubReporter(0.0f, 0.5f);
  first_quarter_of_second_half->Report(1.0f);
  second_half->Report(1.0f);
  ASSERT_EQ(parent->fractions().size(), 2u);
  EXPECT_FLOAT_EQ(parent->fractions()[0], 0.75f);
  EXPECT_EQ(parent->fractions()[1], 1.0f);
}

TEST(ProgressReporter, SubReporterKeepsParentAlive) {
  std::shared_ptr<RecordingProgressReporter> parent = std::make_shared<RecordingProgressReporter>();
  const std::weak_ptr<RecordingProgressReporter> observer = parent;
  const std::shared_ptr<ProgressReporter> sub = parent->GenerateSubReporter(0.0f, 0.5f);
  parent.reset();
  ASSERT_FALSE(observer.expired());
  sub->Report(1.0f);
  EXPECT_FLOAT_EQ(observer.lock()->fractions().back(), 0.5f);
}

TEST(ProgressReporter, RejectsInvalidSubRanges) {
  const std::shared_ptr<RecordingProgressReporter> parent =
      std::make_shared<RecordingProgressReporter>();
  const float not_a_number = std::numeric_limits<float>::quiet_NaN();
  EXPECT_THROW(parent->GenerateSubReporter(-0.1f, 0.5f), std::invalid_argument);
  EXPECT_THROW(parent->GenerateSubReporter(0.6f, 0.5f), std::invalid_argument);
  EXPECT_THROW(parent->GenerateSubReporter(0.5f, 1.1f), std::invalid_argument);
  EXPECT_THROW(parent->GenerateSubReporter(not_a_number, 0.5f), std::invalid_argument);
  EXPECT_NO_THROW(parent->GenerateSubReporter(0.3f, 0.3f));
}

TEST(ProgressReporter, SubReporterRequiresSharedOwnership) {
  RecordingProgressReporter unowned;
  EXPECT_THROW(unowned.GenerateSubReporter(0.0f, 1.0f), std::bad_weak_ptr);
}

}  // namespace phase::core::ports
