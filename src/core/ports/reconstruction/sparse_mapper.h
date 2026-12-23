#ifndef CORE_PORTS_RECONSTRUCTION_SPARSE_MAPPER_H_
#define CORE_PORTS_RECONSTRUCTION_SPARSE_MAPPER_H_

#include <cstddef>
#include <filesystem>
#include <memory>
#include <stop_token>

#include "core/ports/common/progress_reporter.h"
#include "domain/sfm/sparse_mapping_result.h"
#include "domain/sfm/view_graph.h"

namespace phase::core::ports {

class SparseMapper {
 public:
  virtual ~SparseMapper() = default;

  virtual domain::sfm::SparseMappingResult Run(const domain::sfm::ViewGraph& view_graph,
                                               const std::filesystem::path& model_directory,
                                               std::shared_ptr<ProgressReporter> progress_reporter,
                                               std::stop_token stop_token) = 0;

  static constexpr std::size_t kMinImageCount_ = 2;

 protected:
  SparseMapper() = default;
  SparseMapper(const SparseMapper&) = default;
  SparseMapper& operator=(const SparseMapper&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_SPARSE_MAPPER_H_
