#include "core/ports/common/null_progress_reporter.h"

#include <gtest/gtest.h>

#include <memory>

namespace phase::core::ports {

TEST(NullProgressReporter, AcceptsReportsAndSubReporters) {
  const std::shared_ptr<ProgressReporter> reporter = std::make_shared<NullProgressReporter>();
  EXPECT_NO_THROW(reporter->Report(0.0f));
  EXPECT_NO_THROW(reporter->Report(1.0f));
  const std::shared_ptr<ProgressReporter> sub = reporter->GenerateSubReporter(0.1f, 0.9f);
  ASSERT_NE(sub, nullptr);
  EXPECT_NO_THROW(sub->Report(0.5f));
}

}  // namespace phase::core::ports
