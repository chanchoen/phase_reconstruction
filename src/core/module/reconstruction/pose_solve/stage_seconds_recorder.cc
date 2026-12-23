#include "core/module/reconstruction/pose_solve/stage_seconds_recorder.h"

namespace phase::core::module {

StageSecondsRecorder::StageSecondsRecorder(
    std::vector<std::pair<std::string, double>>& stage_seconds)
    : stage_seconds_(stage_seconds), stage_start_(Clock::now()) {}

void StageSecondsRecorder::Finish(const std::string& name) {
  const Clock::time_point now = Clock::now();
  stage_seconds_.emplace_back(name, std::chrono::duration<double>(now - stage_start_).count());
  stage_start_ = now;
}

}  // namespace phase::core::module
