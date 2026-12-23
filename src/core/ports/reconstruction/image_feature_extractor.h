#ifndef CORE_PORTS_RECONSTRUCTION_IMAGE_FEATURE_EXTRACTOR_H_
#define CORE_PORTS_RECONSTRUCTION_IMAGE_FEATURE_EXTRACTOR_H_

#include <cstddef>
#include <stop_token>
#include <vector>

#include "domain/frame/rgb_image.h"
#include "domain/sfm/image_features.h"

namespace phase::core::ports {

class ImageFeatureExtractor {
 public:
  virtual ~ImageFeatureExtractor() = default;

  virtual std::vector<domain::sfm::ImageFeatures> Run(
      const std::vector<domain::frame::RgbImage>& images, std::size_t max_keypoint_count,
      std::stop_token stop_token) = 0;

  static constexpr std::size_t kDefaultMaxKeypointCount_ = 8192;
  static constexpr float kPixelCenter_ = 0.5f;

 protected:
  ImageFeatureExtractor() = default;
  ImageFeatureExtractor(const ImageFeatureExtractor&) = default;
  ImageFeatureExtractor& operator=(const ImageFeatureExtractor&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_IMAGE_FEATURE_EXTRACTOR_H_
