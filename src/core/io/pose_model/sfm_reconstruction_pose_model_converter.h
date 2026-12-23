#ifndef CORE_IO_POSE_MODEL_SFM_RECONSTRUCTION_POSE_MODEL_CONVERTER_H_
#define CORE_IO_POSE_MODEL_SFM_RECONSTRUCTION_POSE_MODEL_CONVERTER_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "core/io/pose_model/parsed_pose_model.h"
#include "domain/sfm/sfm_reconstruction.h"

namespace phase::core::io {

class SfmReconstructionPoseModelConverter {
 public:
  static std::optional<ParsedPoseModel> Run(const domain::sfm::SfmReconstruction& reconstruction);

  static constexpr std::uint32_t kMinTrackLength_ = 2;
  static constexpr std::uint8_t kUnknownColor_ = 128;
  static constexpr double kUnknownError_ = 0.0;

 private:
  static std::optional<PoseModelCameraTable> ConvertCameras(
      const domain::sfm::SfmReconstruction& reconstruction);
  static std::optional<std::vector<domain::frame::SparseImage>> ConvertImages(
      const domain::sfm::SfmReconstruction& reconstruction);
  static std::vector<ParsedPoseModel::Point> ConvertPoints(
      const domain::sfm::SfmReconstruction& reconstruction);
  static std::vector<std::uint32_t> RegisteredImageIds(
      const domain::sfm::SfmReconstruction& reconstruction, std::size_t track);
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_SFM_RECONSTRUCTION_POSE_MODEL_CONVERTER_H_
