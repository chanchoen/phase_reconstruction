#ifndef INFRASTRUCTURE_SFM_SPARSE_MAPPER_WITH_GLOBAL_POSITIONING_H_
#define INFRASTRUCTURE_SFM_SPARSE_MAPPER_WITH_GLOBAL_POSITIONING_H_

#include <filesystem>
#include <memory>
#include <stop_token>

#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/bundle_adjustment_solver.h"
#include "core/ports/reconstruction/global_positioning_solver.h"
#include "core/ports/reconstruction/sparse_mapper.h"
#include "domain/sfm/sparse_mapping_result.h"
#include "domain/sfm/view_graph.h"

namespace phase::infrastructure::sfm {

class SparseMapperWithGlobalPositioning final : public core::ports::SparseMapper {
 public:
  SparseMapperWithGlobalPositioning(
      std::shared_ptr<core::ports::GlobalPositioningSolver> positioning,
      std::shared_ptr<core::ports::BundleAdjustmentSolver> adjustment);

  domain::sfm::SparseMappingResult Run(
      const domain::sfm::ViewGraph& view_graph, const std::filesystem::path& model_directory,
      std::shared_ptr<core::ports::ProgressReporter> progress_reporter,
      std::stop_token stop_token) override;

 private:
  std::shared_ptr<core::ports::GlobalPositioningSolver> positioning_;
  std::shared_ptr<core::ports::BundleAdjustmentSolver> adjustment_;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_SPARSE_MAPPER_WITH_GLOBAL_POSITIONING_H_
