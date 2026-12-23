#ifndef DOMAIN_SFM_IMAGE_FEATURES_H_
#define DOMAIN_SFM_IMAGE_FEATURES_H_

#include <cstddef>
#include <cstdint>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::domain::sfm {

class ImageFeatures {
 public:
  using Keypoints = Eigen::Matrix<float, Eigen::Dynamic, 4>;
  using Descriptors = Eigen::Matrix<std::uint8_t, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;

  static constexpr Eigen::Index kPositionXColumn_ = 0;
  static constexpr Eigen::Index kPositionYColumn_ = 1;
  static constexpr Eigen::Index kScaleColumn_ = 2;
  static constexpr Eigen::Index kOrientationColumn_ = 3;
  static constexpr Eigen::Index kDescriptorSize_ = 128;
  static constexpr float kDescriptorNorm_ = 512.0f;

  bool IsValid() const;
  std::size_t FeatureCount() const;

  const Keypoints& keypoints() const;
  Keypoints& keypoints();
  void set_keypoints(const Keypoints& keypoints);
  const Descriptors& descriptors() const;
  Descriptors& descriptors();
  void set_descriptors(const Descriptors& descriptors);

 private:
  Keypoints keypoints_;
  Descriptors descriptors_ = Descriptors(0, kDescriptorSize_);
};

}  // namespace phase::domain::sfm

#endif  // DOMAIN_SFM_IMAGE_FEATURES_H_
