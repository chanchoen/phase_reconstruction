#include "infrastructure/sfm/sparse_mapper_with_global_positioning.h"

#include <stdexcept>
#include <utility>

#include "core/module/reconstruction/pose_solve/global_sparse_mapping_flow.h"

namespace phase::infrastructure::sfm {

SparseMapperWithGlobalPositioning::SparseMapperWithGlobalPositioning(
    std::shared_ptr<core::ports::GlobalPositioningSolver> positioning,
    std::shared_ptr<core::ports::BundleAdjustmentSolver> adjustment)
    : positioning_(std::move(positioning)), adjustment_(std::move(adjustment)) {
  if (positioning_ == nullptr || adjustment_ == nullptr) {
    throw std::invalid_argument(
        "Global sparse mapping needs a positioning solver and an adjustment solver.");
  }
}

domain::sfm::SparseMappingResult SparseMapperWithGlobalPositioning::Run(
    const domain::sfm::ViewGraph& view_graph, const std::filesystem::path& model_directory,
    std::shared_ptr<core::ports::ProgressReporter> progress_reporter, std::stop_token stop_token) {
  return core::module::GlobalSparseMappingFlow::Run(*positioning_, *adjustment_, view_graph,
                                                    model_directory, std::move(progress_reporter),
                                                    stop_token);
}

}  // namespace phase::infrastructure::sfm
