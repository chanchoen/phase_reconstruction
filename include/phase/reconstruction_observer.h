#ifndef PHASE_RECONSTRUCTION_OBSERVER_H_
#define PHASE_RECONSTRUCTION_OBSERVER_H_

#include <cstddef>

namespace phase {

enum class ReconstructionStage { kDecodeImages, kSolvePoses, kEstimateDepth, kOptimizeGaussians };

class ReconstructionObserver {
 public:
  virtual ~ReconstructionObserver() = default;

  virtual void OnProgress(ReconstructionStage stage, float fraction) = 0;
  virtual void OnUndecodableImages(std::size_t count, std::size_t total) = 0;
  virtual void OnRegisteredImages(std::size_t count, std::size_t total) = 0;

 protected:
  ReconstructionObserver() = default;
  ReconstructionObserver(const ReconstructionObserver&) = default;
  ReconstructionObserver& operator=(const ReconstructionObserver&) = default;
};

}  // namespace phase

#endif  // PHASE_RECONSTRUCTION_OBSERVER_H_
