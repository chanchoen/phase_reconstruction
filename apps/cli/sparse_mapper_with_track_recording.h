#ifndef APPS_CLI_SPARSE_MAPPER_WITH_TRACK_RECORDING_H_
#define APPS_CLI_SPARSE_MAPPER_WITH_TRACK_RECORDING_H_

#include <filesystem>
#include <memory>
#include <stop_token>

#include "core/ports/common/progress_reporter.h"
#include "core/ports/reconstruction/sparse_mapper.h"
#include "domain/sfm/sfm_reconstruction.h"
#include "domain/sfm/sparse_mapping_result.h"
#include "domain/sfm/view_graph.h"

namespace phase::apps::cli {

class SparseMapperWithTrackRecording final : public core::ports::SparseMapper {
 public:
  SparseMapperWithTrackRecording(std::shared_ptr<core::ports::SparseMapper> mapper,
                                 domain::sfm::SfmReconstruction* tracks);

  domain::sfm::SparseMappingResult Run(
      const domain::sfm::ViewGraph& view_graph, const std::filesystem::path& model_directory,
      std::shared_ptr<core::ports::ProgressReporter> progress_reporter,
      std::stop_token stop_token) override;

 private:
  std::shared_ptr<core::ports::SparseMapper> mapper_;
  domain::sfm::SfmReconstruction* tracks_ = nullptr;
};

}  // namespace phase::apps::cli

#endif  // APPS_CLI_SPARSE_MAPPER_WITH_TRACK_RECORDING_H_
