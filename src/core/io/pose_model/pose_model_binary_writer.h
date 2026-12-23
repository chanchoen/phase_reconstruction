#ifndef CORE_IO_POSE_MODEL_POSE_MODEL_BINARY_WRITER_H_
#define CORE_IO_POSE_MODEL_POSE_MODEL_BINARY_WRITER_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

#include "domain/sfm/sfm_reconstruction.h"

namespace phase::core::io {

class PoseModelBinaryWriter {
 public:
  static bool Run(const domain::sfm::SfmReconstruction& reconstruction,
                  const std::filesystem::path& directory);

 private:
  struct ModelLayout {
    std::vector<std::uint8_t> is_written_track;
    std::vector<std::uint64_t> registered_track_lengths;
    std::vector<std::vector<std::uint32_t>> observations_of_image;
    std::vector<std::uint32_t> slot_of_observation;
    std::vector<std::uint64_t> point_id_of_observation;
    std::uint64_t written_track_count = 0;
  };

  static ModelLayout CalculateLayout(const domain::sfm::SfmReconstruction& reconstruction);
  static std::vector<std::uint64_t> CalculatePointIds(const domain::sfm::TrackSet& tracks);
  static std::vector<std::uint8_t> EncodeCameras(
      const domain::sfm::SfmReconstruction& reconstruction);
  static std::vector<std::uint8_t> EncodeImages(
      const domain::sfm::SfmReconstruction& reconstruction, const ModelLayout& layout);
  static std::vector<std::uint8_t> EncodePoints(
      const domain::sfm::SfmReconstruction& reconstruction, const ModelLayout& layout);
  static bool WriteFile(const std::filesystem::path& directory, std::string_view name,
                        const std::vector<std::uint8_t>& bytes);
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_POSE_MODEL_BINARY_WRITER_H_
