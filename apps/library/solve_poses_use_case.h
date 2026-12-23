#ifndef APPS_LIBRARY_SOLVE_POSES_USE_CASE_H_
#define APPS_LIBRARY_SOLVE_POSES_USE_CASE_H_

#include <memory>
#include <stop_token>
#include <string>
#include <vector>

#include "core/module/reconstruction/pose_solve/pose_solve_with_sfm.h"
#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/image_feature_extractor.h"
#include "core/ports/reconstruction/image_feature_matcher.h"
#include "core/ports/reconstruction/sparse_mapper.h"

namespace phase::apps::library {

class SolvePosesUseCase {
 public:
  static core::module::PoseSolveWithSfmResult Run(
      const std::vector<std::string>& image_names,
      const core::module::PoseSolveWithSfmOptions& options,
      std::shared_ptr<core::ports::ImageFeatureExtractor> feature_extractor,
      std::shared_ptr<core::ports::ImageFeatureMatcher> feature_matcher,
      std::shared_ptr<core::ports::SparseMapper> sparse_mapper,
      std::shared_ptr<core::ports::ProgressReporter> progress, std::stop_token stop_token);

 private:
  static std::string FailureText(const core::module::PoseSolveWithSfmResult& solved);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_SOLVE_POSES_USE_CASE_H_
