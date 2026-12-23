#ifndef CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_STAGE_SECONDS_RECORDER_H_
#define CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_STAGE_SECONDS_RECORDER_H_

#include <chrono>
#include <string>
#include <utility>
#include <vector>

namespace phase::core::module {

class StageSecondsRecorder {
 public:
  explicit StageSecondsRecorder(std::vector<std::pair<std::string, double>>& stage_seconds);
  StageSecondsRecorder(const StageSecondsRecorder&) = delete;
  StageSecondsRecorder& operator=(const StageSecondsRecorder&) = delete;

  void Finish(const std::string& name);

 private:
  using Clock = std::chrono::steady_clock;

  std::vector<std::pair<std::string, double>>& stage_seconds_;
  Clock::time_point stage_start_;
};

}  // namespace phase::core::module

#endif  // CORE_MODULE_RECONSTRUCTION_POSE_SOLVE_STAGE_SECONDS_RECORDER_H_
