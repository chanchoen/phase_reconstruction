#ifndef PHASE_GAUSSIAN_SPLAT_RECONSTRUCTOR_H_
#define PHASE_GAUSSIAN_SPLAT_RECONSTRUCTOR_H_

#include <cstddef>
#include <filesystem>
#include <memory>
#include <stop_token>

#include "phase/image_sequence.h"
#include "phase/reconstructed_gaussian_splats.h"
#include "phase/reconstruction_observer.h"

namespace phase {

enum class GaussianSplatQuality { kDraft, kStandard, kHigh };

class GaussianSplatReconstructor {
 public:
  explicit GaussianSplatReconstructor(const std::filesystem::path& models_directory);

  std::shared_ptr<const ReconstructedGaussianSplats> Run(const ImageSequence& images,
                                                         ImageOrder image_order,
                                                         GaussianSplatQuality quality,
                                                         std::size_t iterations_per_image,
                                                         ReconstructionObserver& observer,
                                                         std::stop_token stop_token) const;

  static constexpr std::size_t kDefaultIterationsPerImage_ = 10;

 private:
  std::filesystem::path models_directory_;
};

}  // namespace phase

#endif  // PHASE_GAUSSIAN_SPLAT_RECONSTRUCTOR_H_
