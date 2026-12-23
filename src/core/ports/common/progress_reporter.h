#ifndef CORE_PORTS_COMMON_PROGRESS_REPORTER_H_
#define CORE_PORTS_COMMON_PROGRESS_REPORTER_H_

#include <cstddef>
#include <memory>

namespace phase::core::ports {

class ProgressReporter : public std::enable_shared_from_this<ProgressReporter> {
 public:
  virtual ~ProgressReporter() = default;

  virtual void Report(float fraction) = 0;

  void ReportSteps(std::size_t done, std::size_t total);

  std::shared_ptr<ProgressReporter> GenerateSubReporter(float start_fraction, float end_fraction);

 protected:
  ProgressReporter() = default;
  ProgressReporter(const ProgressReporter&) = default;
  ProgressReporter& operator=(const ProgressReporter&) = default;

 private:
  class SubProgressReporter;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_COMMON_PROGRESS_REPORTER_H_
