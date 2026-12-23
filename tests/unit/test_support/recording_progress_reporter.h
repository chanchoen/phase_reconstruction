#ifndef TEST_UNIT_TEST_SUPPORT_RECORDING_PROGRESS_REPORTER_H_
#define TEST_UNIT_TEST_SUPPORT_RECORDING_PROGRESS_REPORTER_H_

#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

#include "core/ports/common/progress_reporter.h"

namespace phase::test_support {

class RecordingProgressReporter final : public core::ports::ProgressReporter {
 public:
  void Report(float fraction) override {
    const std::lock_guard<std::mutex> lock(mutex_);
    fractions_.push_back(fraction);
    threads_.push_back(std::this_thread::get_id());
    latest_.store(fraction);
  }

  std::vector<float> fractions() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return fractions_;
  }
  std::vector<std::thread::id> threads() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return threads_;
  }
  float latest() const { return latest_.load(); }

 private:
  mutable std::mutex mutex_;
  std::vector<float> fractions_;
  std::vector<std::thread::id> threads_;
  std::atomic<float> latest_{0.0f};
};

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_RECORDING_PROGRESS_REPORTER_H_
