#ifndef DOMAIN_FRAME_VIEW_IMAGE_SKIP_REASON_H_
#define DOMAIN_FRAME_VIEW_IMAGE_SKIP_REASON_H_

namespace phase::domain::frame {

enum class ViewImageSkipReason {
  kDistortedCamera,
  kUnsupportedCameraModel,
  kInvalidCamera,
  kInvalidName,
  kMissingFile,
  kUnreadableFile,
  kSizeMismatch,
  kUndistortionFailed,
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_VIEW_IMAGE_SKIP_REASON_H_
