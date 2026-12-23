#ifndef CORE_IO_POSE_MODEL_POSE_MODEL_FORMAT_CONSTANTS_H_
#define CORE_IO_POSE_MODEL_POSE_MODEL_FORMAT_CONSTANTS_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace phase::core::io {

class PoseModelFormatConstants {
 public:
  static constexpr std::size_t kPoseTranslationValue_ = 4;
  static constexpr std::string_view kDatasetFolder_ = "colmap";
  static constexpr std::string_view kCamerasBinaryFile_ = "cameras.bin";
  static constexpr std::string_view kImagesBinaryFile_ = "images.bin";
  static constexpr std::string_view kPointsBinaryFile_ = "points3D.bin";
  static constexpr std::string_view kCamerasTextFile_ = "cameras.txt";
  static constexpr std::string_view kImagesTextFile_ = "images.txt";
  static constexpr std::string_view kPointsTextFile_ = "points3D.txt";
  static constexpr std::array<std::string_view, 3> kBinaryFiles_ = {
      kCamerasBinaryFile_, kImagesBinaryFile_, kPointsBinaryFile_};
  static constexpr std::array<std::string_view, 3> kTextFiles_ = {
      kCamerasTextFile_, kImagesTextFile_, kPointsTextFile_};

  static constexpr std::size_t kPoseValueCount_ = 7;

  static constexpr std::uint64_t kCameraRecordBytes_ = 24;
  static constexpr std::uint64_t kMinImageRecordBytes_ = 73;
  static constexpr std::uint64_t kPoint2dBytes_ = 24;
  static constexpr std::uint64_t kMinPointRecordBytes_ = 51;
  static constexpr std::uint64_t kTrackElementBytes_ = 8;

  static constexpr std::uint64_t kMaxTextFileBytes_ = std::uint64_t{1} << 34;
  static constexpr std::size_t kCameraIdColumn_ = 0;
  static constexpr std::size_t kCameraModelColumn_ = 1;
  static constexpr std::size_t kCameraWidthColumn_ = 2;
  static constexpr std::size_t kCameraHeightColumn_ = 3;
  static constexpr std::size_t kCameraParameterColumn_ = 4;
  static constexpr std::size_t kImageIdColumn_ = 0;
  static constexpr std::size_t kImagePoseColumn_ = 1;
  static constexpr std::size_t kImageCameraIdColumn_ = 8;
  static constexpr std::size_t kImageNameColumn_ = 9;
  static constexpr std::size_t kObservationValueCount_ = 3;
  static constexpr std::size_t kPointIdColumn_ = 0;
  static constexpr std::size_t kPointPositionColumn_ = 1;
  static constexpr std::size_t kPointColorColumn_ = 4;
  static constexpr std::size_t kPointErrorColumn_ = 7;
  static constexpr std::size_t kPointTrackColumn_ = 8;
  static constexpr std::size_t kTrackElementValueCount_ = 2;
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_POSE_MODEL_FORMAT_CONSTANTS_H_
