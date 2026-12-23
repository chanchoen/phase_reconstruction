#ifndef PHASE_POINT_CLOUD_RECONSTRUCTOR_H_
#define PHASE_POINT_CLOUD_RECONSTRUCTOR_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <stop_token>
#include <vector>

// The photos or video to point cloud API of phase::point_cloud. It needs the standard library only,
// so a project whose own headers share paths with src/ can include it.
namespace phase {

enum class PointCloudReconstructionStage { kReadPhotos, kDecodeVideo, kSolvePoses, kEstimateDepth };

// Calls can arrive from a worker thread. Stages come one after another, in the order above.
class PointCloudReconstructionObserver {
 public:
  virtual ~PointCloudReconstructionObserver() = default;

  virtual void OnProgress(PointCloudReconstructionStage stage, float fraction) = 0;
  virtual void OnUnreadablePhotos(std::size_t count, std::size_t total) = 0;
  virtual void OnRegisteredImages(std::size_t count, std::size_t total) = 0;
};

// Z is up. The scale is arbitrary: images alone do not give a metric size.
class ReconstructedPointCloud {
 public:
  ReconstructedPointCloud(std::vector<float> positions, std::vector<std::uint8_t> colors);

  // x, y, z of each point.
  const std::vector<float>& positions() const;
  // r, g, b of each point.
  const std::vector<std::uint8_t>& colors() const;

 private:
  std::vector<float> positions_;
  std::vector<std::uint8_t> colors_;
};

// Both runs return nullptr when stopped and throw std::runtime_error with a message for the user
// when no point cloud can be made. The images must come from one camera with fixed settings.
class PointCloudReconstructor {
 public:
  // The folder phase_package_depth_model fills: "models" beside the program.
  explicit PointCloudReconstructor(const std::filesystem::path& models_directory);

  // Photos are taken in the natural order of their file names. Unreadable ones are left out.
  std::shared_ptr<const ReconstructedPointCloud> RunWithPhotos(
      const std::vector<std::filesystem::path>& photo_paths,
      PointCloudReconstructionObserver& observer, std::stop_token stop_token) const;

  std::shared_ptr<const ReconstructedPointCloud> RunWithVideo(
      const std::filesystem::path& video_path, PointCloudReconstructionObserver& observer,
      std::stop_token stop_token) const;

 private:
  std::filesystem::path depth_model_directory_;
};

}  // namespace phase

#endif  // PHASE_POINT_CLOUD_RECONSTRUCTOR_H_
