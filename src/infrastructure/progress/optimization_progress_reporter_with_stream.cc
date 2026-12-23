#include "infrastructure/progress/optimization_progress_reporter_with_stream.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace phase::infrastructure::progress {

OptimizationProgressReporterWithStream::OptimizationProgressReporterWithStream(std::ostream* stream,
                                                                               std::string label)
    : stream_(stream), label_(std::move(label)), start_(Clock::now()), last_line_(start_) {}

void OptimizationProgressReporterWithStream::Report(float) {}

void OptimizationProgressReporterWithStream::ReportIteration(
    const domain::splat::IterationReport& report, int max_iterations) {
  if (stream_ == nullptr || max_iterations <= 0) {
    return;
  }
  const Clock::time_point now = Clock::now();
  const int completed = report.iteration() + 1;
  const int every = std::max(1, max_iterations / kReportCount_);
  const double silent = std::chrono::duration<double>(now - last_line_).count();
  if (completed != 1 && completed != max_iterations && completed % every != 0 &&
      silent < kMaxSilentSeconds_) {
    return;
  }
  last_line_ = now;
  const double elapsed = std::chrono::duration<double>(now - start_).count();
  const double per_iteration = elapsed / static_cast<double>(completed);
  const double remaining = per_iteration * static_cast<double>(max_iterations - completed);
  char numbers[kNumbersBufferBytes_];
  std::snprintf(numbers, sizeof(numbers), "%.3f s/iteration", per_iteration);
  char psnr[kPsnrBufferBytes_];
  std::snprintf(psnr, sizeof(psnr), "%.2f dB", report.peak_signal_to_noise_ratio());
  *stream_ << label_ << ": iteration " << completed << "/" << max_iterations << " ("
           << static_cast<int>(std::floor(kPercent_ * completed / max_iterations)) << "%), "
           << numbers << ", ETA " << FormatDuration(remaining) << ", "
           << FormatCount(report.gaussian_count()) << " Gaussians, fit PSNR " << psnr
           << " (last view)" << std::endl;
}

std::string OptimizationProgressReporterWithStream::FormatDuration(double seconds) {
  const long long total = static_cast<long long>(std::llround(std::max(0.0, seconds)));
  const long long hours = total / kSecondsPerHour_;
  const long long minutes = (total % kSecondsPerHour_) / kSecondsPerMinute_;
  const long long rest = total % kSecondsPerMinute_;
  if (hours > 0) {
    return std::to_string(hours) + " h " + std::to_string(minutes) + " min";
  }
  if (minutes > 0) {
    return std::to_string(minutes) + " min " + std::to_string(rest) + " s";
  }
  return std::to_string(rest) + " s";
}

std::string OptimizationProgressReporterWithStream::FormatCount(long long count) {
  std::string digits = std::to_string(count < 0 ? -count : count);
  for (int position = static_cast<int>(digits.size()) - 3; position > 0; position -= 3) {
    digits.insert(static_cast<std::size_t>(position), ",");
  }
  return count < 0 ? "-" + digits : digits;
}

void OptimizationProgressReporterWithStream::ReportSnapshot(
    std::shared_ptr<const domain::splat::GaussianSet>, int) {}

}  // namespace phase::infrastructure::progress
