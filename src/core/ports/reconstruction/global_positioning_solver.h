#ifndef CORE_PORTS_RECONSTRUCTION_GLOBAL_POSITIONING_SOLVER_H_
#define CORE_PORTS_RECONSTRUCTION_GLOBAL_POSITIONING_SOLVER_H_

#include <cstddef>
#include <stop_token>

#include "domain/sfm/optimized_reconstruction.h"
#include "domain/sfm/sfm_reconstruction.h"

namespace phase::core::ports {

class GlobalPositioningSolver {
 public:
  virtual ~GlobalPositioningSolver() = default;

  virtual domain::sfm::OptimizedReconstruction Run(
      const domain::sfm::SfmReconstruction& reconstruction, std::stop_token stop_token) = 0;

  static constexpr double kHuberScale_ = 0.1;
  static constexpr std::size_t kMaxIterationCount_ = 100;

 protected:
  GlobalPositioningSolver() = default;
  GlobalPositioningSolver(const GlobalPositioningSolver&) = default;
  GlobalPositioningSolver& operator=(const GlobalPositioningSolver&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_GLOBAL_POSITIONING_SOLVER_H_
