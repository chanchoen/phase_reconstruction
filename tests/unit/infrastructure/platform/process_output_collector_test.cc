#include "infrastructure/platform/process_output_collector.h"

#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <vector>

namespace phase::infrastructure::platform {

class ProcessOutputCollectorTestConsumer final : public ProcessErrorLineConsumer {
 public:
  void Consume(std::string_view line) override { lines_.emplace_back(line); }
  const std::vector<std::string>& lines() const { return lines_; }

 private:
  std::vector<std::string> lines_;
};

TEST(ProcessOutputCollectorTest, SplitsErrorBytesIntoLinesAndKeepsTheTail) {
  ProcessOutputCollectorTestConsumer consumer;
  ProcessOutputCollector collector(&consumer);
  collector.AppendErrorBytes("first\r\nsec");
  collector.AppendErrorBytes("ond\n\nthird");
  ProcessOutput exit_status;
  exit_status.set_exit_code(3);
  const ProcessOutput output = collector.Finish(exit_status, true);
  EXPECT_EQ(consumer.lines(), (std::vector<std::string>{"first", "second", "third"}));
  EXPECT_EQ(output.error_tail(), "first\nsecond\nthird");
  EXPECT_EQ(output.exit_code(), 3);
  EXPECT_TRUE(output.was_stopped());
}

TEST(ProcessOutputCollectorTest, KeepsOnlyTheLastTailLines) {
  ProcessOutputCollector collector(nullptr);
  for (std::size_t index = 0; index < ProcessOutputCollector::kErrorTailLineCount_ + 5; ++index) {
    collector.AppendErrorBytes("line " + std::to_string(index) + "\n");
  }
  const ProcessOutput output = collector.Finish(ProcessOutput(), false);
  EXPECT_EQ(output.error_tail().rfind("line 5\n", 0), 0u);
  EXPECT_FALSE(output.was_stopped());
}

TEST(ProcessOutputCollectorTest, TruncatesStandardOutputAtItsLimit) {
  ProcessOutputCollector collector(nullptr);
  collector.AppendOutputBytes(
      std::string(ProcessOutputCollector::kMaxStandardOutputBytes_ - 2, 'a'));
  collector.AppendOutputBytes("bcd");
  const ProcessOutput output = collector.Finish(ProcessOutput(), false);
  EXPECT_EQ(output.standard_output().size(), ProcessOutputCollector::kMaxStandardOutputBytes_);
  EXPECT_TRUE(output.standard_output_truncated());
  EXPECT_EQ(output.standard_output().substr(output.standard_output().size() - 2), "bc");
}

}  // namespace phase::infrastructure::platform
