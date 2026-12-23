#include "infrastructure/platform/process_output.h"

#include <gtest/gtest.h>

#include <string>

namespace phase::infrastructure::platform {

TEST(ProcessOutputTest, KeepsTheValuesItIsGiven) {
  ProcessOutput value;
  value.set_exit_code(7);
  EXPECT_EQ(value.exit_code(), 7);
  value.set_term_signal(7);
  EXPECT_EQ(value.term_signal(), 7);
  value.set_was_stopped(true);
  EXPECT_EQ(value.was_stopped(), true);
  value.set_standard_output("name");
  EXPECT_EQ(value.standard_output(), "name");
  value.set_standard_output_truncated(true);
  EXPECT_EQ(value.standard_output_truncated(), true);
  value.set_error_tail("name");
  EXPECT_EQ(value.error_tail(), "name");
}

}  // namespace phase::infrastructure::platform
