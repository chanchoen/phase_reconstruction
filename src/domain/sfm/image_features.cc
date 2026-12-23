#include "domain/sfm/image_features.h"

namespace phase::domain::sfm {

bool ImageFeatures::IsValid() const {
  return descriptors_.cols() == kDescriptorSize_ && descriptors_.rows() == keypoints_.rows();
}

std::size_t ImageFeatures::FeatureCount() const {
  return static_cast<std::size_t>(keypoints_.rows());
}

const ImageFeatures::Keypoints& ImageFeatures::keypoints() const {
  return keypoints_;
}

ImageFeatures::Keypoints& ImageFeatures::keypoints() {
  return keypoints_;
}

void ImageFeatures::set_keypoints(const Keypoints& keypoints) {
  keypoints_ = keypoints;
}

const ImageFeatures::Descriptors& ImageFeatures::descriptors() const {
  return descriptors_;
}

ImageFeatures::Descriptors& ImageFeatures::descriptors() {
  return descriptors_;
}

void ImageFeatures::set_descriptors(const Descriptors& descriptors) {
  descriptors_ = descriptors;
}

}  // namespace phase::domain::sfm
