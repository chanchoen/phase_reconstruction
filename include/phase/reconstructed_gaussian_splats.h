#ifndef PHASE_RECONSTRUCTED_GAUSSIAN_SPLATS_H_
#define PHASE_RECONSTRUCTED_GAUSSIAN_SPLATS_H_

#include <cstddef>
#include <vector>

namespace phase {

class ReconstructedGaussianSplats {
 public:
  ReconstructedGaussianSplats(int sh_degree, std::vector<float> positions,
                              std::vector<float> log_scales, std::vector<float> rotations,
                              std::vector<float> logit_opacities,
                              std::vector<float> sh_coefficients);

  std::size_t size() const;
  int sh_degree() const;
  const std::vector<float>& positions() const;
  const std::vector<float>& log_scales() const;
  const std::vector<float>& rotations() const;
  const std::vector<float>& logit_opacities() const;
  const std::vector<float>& sh_coefficients() const;

  static constexpr int kMaxShDegree_ = 3;
  static constexpr std::size_t kPositionValueCount_ = 3;
  static constexpr std::size_t kScaleValueCount_ = 3;
  static constexpr std::size_t kRotationValueCount_ = 4;
  static constexpr std::size_t kColorChannelCount_ = 3;

 private:
  bool IsConsistent() const;

  int sh_degree_ = 0;
  std::vector<float> positions_;
  std::vector<float> log_scales_;
  std::vector<float> rotations_;
  std::vector<float> logit_opacities_;
  std::vector<float> sh_coefficients_;
};

}  // namespace phase

#endif  // PHASE_RECONSTRUCTED_GAUSSIAN_SPLATS_H_
