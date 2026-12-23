#ifndef APPS_LIBRARY_POSE_SOLVER_H_
#define APPS_LIBRARY_POSE_SOLVER_H_

#include <memory>
#include <stop_token>
#include <string>
#include <vector>

#include "core/module/reconstruction/pose_solve/pose_solve_with_sfm.h"
#include "core/ports/common/progress_reporter.h"
#include "domain/frame/sparse_model.h"
#include "domain/sfm/sfm_reconstruction.h"

namespace phase::apps::library {

// Structure from motion on the Vulkan device. Throws std::runtime_error with a message for the user
// when it fails; the caller checks is_stopped(). On success `tracks` holds the solved poses with the
// 2D observations of every point, colored and in the same world frame as the result.
class PoseSolver {
 public:
  static core::module::PoseSolveWithSfmResult Run(
      const std::vector<std::string>& image_names,
      const core::module::PoseSolveWithSfmOptions& options,
      std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token,
      domain::sfm::SfmReconstruction* tracks = nullptr);

 private:
  static void MatchSolvedModel(const domain::frame::SparseModel& model,
                               domain::sfm::SfmReconstruction* tracks);
  static std::string FailureText(const core::module::PoseSolveWithSfmResult& solved);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_POSE_SOLVER_H_
