#include "infrastructure/progress/progress_reporter_with_stream.h"

#include <gtest/gtest.h>

#include <memory>
#include <sstream>

namespace phase::infrastructure::progress {

TEST(ProgressReporterWithStream, PrintsOncePerCrossedStep) {
  std::ostringstream stream;
  ProgressReporterWithStream reporter(&stream, "Scene optimization");
  for (int iteration = 1; iteration <= 1000; ++iteration) {
    reporter.Report(static_cast<float>(iteration) / 1000.0f);
  }
  const std::string text = stream.str();
  EXPECT_EQ(text.find("Scene optimization: 10%\n"), 0u);
  EXPECT_NE(text.find("Scene optimization: 50%\n"), std::string::npos);
  EXPECT_NE(text.find("Scene optimization: 100%\n"), std::string::npos);
  std::size_t lines = 0;
  for (const auto& character : text) {
    lines += character == '\n' ? 1 : 0;
  }
  EXPECT_EQ(lines, 10u);
}

TEST(ProgressReporterWithStream, IgnoresRepeatedDecreasingAndInvalidFractions) {
  std::ostringstream stream;
  ProgressReporterWithStream reporter(&stream, "p", 25);
  reporter.Report(0.1f);
  reporter.Report(0.3f);
  reporter.Report(0.3f);
  reporter.Report(0.2f);
  reporter.Report(-1.0f);
  reporter.Report(2.0f);
  EXPECT_EQ(stream.str(), "p: 25%\np: 100%\n");
}

TEST(ProgressReporterWithStream, NullStreamPrintsNothingAndSubReportersForward) {
  std::shared_ptr<ProgressReporterWithStream> silent =
      std::make_shared<ProgressReporterWithStream>(nullptr, "p");
  silent->Report(1.0f);

  std::ostringstream stream;
  std::shared_ptr<ProgressReporterWithStream> reporter =
      std::make_shared<ProgressReporterWithStream>(&stream, "p", 50);
  reporter->GenerateSubReporter(0.5f, 1.0f)->Report(0.0f);
  EXPECT_EQ(stream.str(), "p: 50%\n");
}

}  // namespace phase::infrastructure::progress
