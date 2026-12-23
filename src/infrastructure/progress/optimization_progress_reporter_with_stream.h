#ifndef INFRASTRUCTURE_PROGRESS_OPTIMIZATION_PROGRESS_REPORTER_WITH_STREAM_H_
#define INFRASTRUCTURE_PROGRESS_OPTIMIZATION_PROGRESS_REPORTER_WITH_STREAM_H_

#include <chrono>
#include <ostream>
#include <string>

#include "core/ports/reconstruction/optimization_progress_reporter.h"

namespace phase::infrastructure::progress {

class OptimizationProgressReporterWithStream final
    : public core::ports::OptimizationProgressReporter {
 public:
  OptimizationProgressReporterWithStream(std::ostream* stream, std::string label);

  void Report(float fraction) override;
  void ReportSnapshot(std::shared_ptr<const domain::splat::GaussianSet> snapshot,
                      int iteration) override;
  void ReportIteration(const domain::splat::IterationReport& report, int max_iterations) override;

  static std::string FormatDuration(double seconds);
  static std::string FormatCount(long long count);

  static constexpr double kMaxSilentSeconds_ = 15.0;

 private:
  using Clock = std::chrono::steady_clock;

  std::ostream* stream_ = nullptr;
  std::string label_;
  Clock::time_point start_;
  Clock::time_point last_line_;
  static constexpr int kReportCount_ = 100;
  static constexpr std::size_t kNumbersBufferBytes_ = 96;
  static constexpr std::size_t kPsnrBufferBytes_ = 64;
  static constexpr double kPercent_ = 100.0;
  static constexpr long long kSecondsPerHour_ = 3600;
  static constexpr long long kSecondsPerMinute_ = 60;
};

}  // namespace phase::infrastructure::progress

#endif  // INFRASTRUCTURE_PROGRESS_OPTIMIZATION_PROGRESS_REPORTER_WITH_STREAM_H_
