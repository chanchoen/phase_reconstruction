#include "apps/cli/sparse_mapper_with_track_recording.h"

#include <utility>

namespace phase::apps::cli {

SparseMapperWithTrackRecording::SparseMapperWithTrackRecording(
    std::shared_ptr<core::ports::SparseMapper> mapper, domain::sfm::SfmReconstruction* tracks)
    : mapper_(std::move(mapper)), tracks_(tracks) {}

domain::sfm::SparseMappingResult SparseMapperWithTrackRecording::Run(
    const domain::sfm::ViewGraph& view_graph, const std::filesystem::path& model_directory,
    std::shared_ptr<core::ports::ProgressReporter> progress_reporter, std::stop_token stop_token) {
  domain::sfm::SparseMappingResult mapped =
      mapper_->Run(view_graph, model_directory, std::move(progress_reporter), stop_token);
  *tracks_ = mapped.reconstruction();
  return mapped;
}

}  // namespace phase::apps::cli
