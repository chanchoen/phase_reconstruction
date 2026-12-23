#ifndef PHASE_POINT_CLOUD_RECONSTRUCTOR_H_
#define PHASE_POINT_CLOUD_RECONSTRUCTOR_H_

#include <filesystem>
#include <memory>
#include <stop_token>

#include "phase/image_sequence.h"
#include "phase/reconstructed_point_cloud.h"
#include "phase/reconstruction_observer.h"

namespace phase {

class PointCloudReconstructor {
 public:
  explicit PointCloudReconstructor(const std::filesystem::path& models_directory);

  std::shared_ptr<const ReconstructedPointCloud> Run(const ImageSequence& images,
                                                     ImageOrder image_order,
                                                     ReconstructionObserver& observer,
                                                     std::stop_token stop_token) const;

 private:
  std::filesystem::path models_directory_;
};

}  // namespace phase

#endif  // PHASE_POINT_CLOUD_RECONSTRUCTOR_H_
