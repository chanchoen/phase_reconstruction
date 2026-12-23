#include "infrastructure/progress/optimization_progress_reporter_with_stream.h"

#include <gtest/gtest.h>

#include <regex>
#include <sstream>
#include <string>

namespace phase::infrastructure::progress {

static domain::splat::IterationReport Iteration(int index, int gaussians) {
  domain::splat::IterationReport report;
  report.set_iteration(index);
  report.set_gaussian_count(gaussians);
  report.set_peak_signal_to_noise_ratio(18.214);
  return report;
}

TEST(OptimizationProgressReporterWithStream, PrintsTheFirstEveryHundredthAndTheLastIteration) {
  std::ostringstream stream;
  OptimizationProgressReporterWithStream reporter(&stream, "Scene optimization");
  for (int index = 0; index < 1000; ++index) {
    reporter.Report(static_cast<float>(index + 1) / 1000.0f);
    reporter.ReportIteration(Iteration(index, 58661), 1000);
  }
  const std::string text = stream.str();
  std::istringstream lines(text);
  std::string line;
  int count = 0;
  const std::regex shape(
      "Scene optimization: iteration [0-9]+/1000 \\([0-9]+%\\), [0-9.]+ s/iteration, ETA "
      "[0-9]+ (s|min [0-9]+ s|h [0-9]+ min), 58,661 Gaussians, fit PSNR 18\\.21 dB \\(last "
      "view\\)");
  while (std::getline(lines, line)) {
    ++count;
    EXPECT_TRUE(std::regex_match(line, shape)) << line;
  }
  EXPECT_EQ(count, 1 + 100);
  EXPECT_NE(text.find("iteration 1/1000 (0%)"), std::string::npos);
  EXPECT_NE(text.find("iteration 10/1000 (1%)"), std::string::npos);
  EXPECT_NE(text.find("iteration 1000/1000 (100%)"), std::string::npos);
}

TEST(OptimizationProgressReporterWithStream, FormatsDurationsAndCounts) {
  EXPECT_EQ(OptimizationProgressReporterWithStream::FormatDuration(42.4), "42 s");
  EXPECT_EQ(OptimizationProgressReporterWithStream::FormatDuration(1966.0), "32 min 46 s");
  EXPECT_EQ(OptimizationProgressReporterWithStream::FormatDuration(4000.0), "1 h 6 min");
  EXPECT_EQ(OptimizationProgressReporterWithStream::FormatCount(1234567), "1,234,567");
  EXPECT_EQ(OptimizationProgressReporterWithStream::FormatCount(999), "999");
  OptimizationProgressReporterWithStream silent(nullptr, "x");
  silent.ReportIteration(Iteration(0, 1), 1);
}

}  // namespace phase::infrastructure::progress
