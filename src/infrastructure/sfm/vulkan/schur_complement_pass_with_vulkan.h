#ifndef INFRASTRUCTURE_SFM_VULKAN_SCHUR_COMPLEMENT_PASS_WITH_VULKAN_H_
#define INFRASTRUCTURE_SFM_VULKAN_SCHUR_COMPLEMENT_PASS_WITH_VULKAN_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "infrastructure/sfm/vulkan/sparse_least_squares_gpu_types.h"
#include "infrastructure/sfm/vulkan/sparse_least_squares_kernels.h"
#include "infrastructure/vulkan/compute/vulkan_compute_kernel.h"
#include "infrastructure/vulkan/compute/vulkan_compute_recording.h"
#include "infrastructure/vulkan/runtime/vulkan_device.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::infrastructure::sfm {

class SchurComplementTopology {
 public:
  std::size_t ObservationCount() const;
  std::size_t CameraCount() const;
  std::size_t PointCount() const;

  const std::vector<std::uint32_t>& observation_cameras() const;
  std::vector<std::uint32_t>& observation_cameras();
  void set_observation_cameras(const std::vector<std::uint32_t>& observation_cameras);
  const std::vector<std::uint32_t>& observation_points() const;
  std::vector<std::uint32_t>& observation_points();
  void set_observation_points(const std::vector<std::uint32_t>& observation_points);
  const std::vector<std::uint32_t>& point_offsets() const;
  std::vector<std::uint32_t>& point_offsets();
  void set_point_offsets(const std::vector<std::uint32_t>& point_offsets);
  const std::vector<std::uint32_t>& camera_shared() const;
  std::vector<std::uint32_t>& camera_shared();
  void set_camera_shared(const std::vector<std::uint32_t>& camera_shared);
  std::size_t shared_count() const;
  void set_shared_count(std::size_t shared_count);

 private:
  std::vector<std::uint32_t> observation_cameras_;
  std::vector<std::uint32_t> observation_points_;
  std::vector<std::uint32_t> point_offsets_;
  std::vector<std::uint32_t> camera_shared_;
  std::size_t shared_count_ = 0;
};

class SchurComplementBlocks {
 public:
  const Eigen::VectorXd& gradient() const;
  Eigen::VectorXd& gradient();
  void set_gradient(const Eigen::VectorXd& gradient);
  const Eigen::VectorXd& right_hand_side() const;
  Eigen::VectorXd& right_hand_side();
  void set_right_hand_side(const Eigen::VectorXd& right_hand_side);
  const Eigen::VectorXd& diagonal() const;
  Eigen::VectorXd& diagonal();
  void set_diagonal(const Eigen::VectorXd& diagonal);
  const std::vector<Eigen::MatrixXd>& blocks() const;
  std::vector<Eigen::MatrixXd>& blocks();
  void set_blocks(const std::vector<Eigen::MatrixXd>& blocks);

 private:
  Eigen::VectorXd gradient_;
  Eigen::VectorXd right_hand_side_;
  Eigen::VectorXd diagonal_;
  std::vector<Eigen::MatrixXd> blocks_;
};

class SchurBackSubstitution {
 public:
  const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps() const;
  Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps();
  void set_point_steps(const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps);
  double predicted_decrease() const;
  void set_predicted_decrease(double predicted_decrease);

 private:
  Eigen::Matrix<double, Eigen::Dynamic, 3> point_steps_;
  double predicted_decrease_ = 0.0;
};

class SchurComplementPassWithVulkan {
 public:
  static constexpr std::size_t kStateSlotCount_ = PHASE_SFM_STATE_SLOT_COUNT;

  SchurComplementPassWithVulkan(std::shared_ptr<vulkan::VulkanDevice> device,
                                const VulkanLeastSquaresKernelSet& kernels);
  ~SchurComplementPassWithVulkan();
  SchurComplementPassWithVulkan(const SchurComplementPassWithVulkan&) = delete;
  SchurComplementPassWithVulkan& operator=(const SchurComplementPassWithVulkan&) = delete;

  void SetTopology(const SchurComplementTopology& topology);
  template <typename Record>
  void UploadState(std::size_t slot, const std::vector<Record>& records) {
    UploadStateBytes(slot, records.data(), records.size() * sizeof(Record));
  }
  void Linearize(float huber_scale);
  SchurComplementBlocks CalculateBlocks(float damping);
  Eigen::VectorXd ApplySchurComplement(const Eigen::VectorXd& input, float damping);
  SchurBackSubstitution BackSubstitute(const Eigen::VectorXd& step, float damping);
  std::size_t ReducedSize() const;

 private:
  struct Resources;

  struct Sizes {
    std::uint32_t observation_count = 0;
    std::uint32_t camera_count = 0;
    std::uint32_t point_count = 0;
    std::uint32_t shared_count = 0;
    std::uint32_t chunk_count = 0;
    std::uint32_t camera_record_size = 0;
    std::uint32_t reduced_output_size = 0;
  };

  struct CameraChunks {
    std::vector<GpuCameraChunk> chunks;
    std::vector<std::uint32_t> offsets;
  };

  static void ValidateTopology(const SchurComplementTopology& topology);
  static std::vector<std::uint32_t> CalculateSharedOfPoint(const SchurComplementTopology& topology);
  void UploadTopology(const SchurComplementTopology& topology);
  std::vector<std::uint32_t> CalculateCameraOffsets(const SchurComplementTopology& topology) const;
  std::vector<std::uint32_t> CalculateCameraObservations(
      const SchurComplementTopology& topology,
      const std::vector<std::uint32_t>& camera_offsets) const;
  CameraChunks CalculateCameraChunks(const std::vector<std::uint32_t>& camera_offsets) const;
  void AcquireTopologyBuffers(const CameraChunks& camera_chunks);
  void UploadStateBytes(std::size_t slot, const void* values, std::size_t byte_count);
  VulkanLeastSquaresConstants CalculateConstants(std::uint32_t item_count, float damping) const;
  std::vector<vulkan::VulkanBufferUse> CalculateTopologyBufferUses() const;
  void UploadReducedInput(vulkan::VulkanComputeRecording& recording, const Eigen::VectorXd& input);
  void DispatchCameraPasses(vulkan::VulkanComputeRecording& recording, float damping);
  void DispatchPointPass(vulkan::VulkanComputeRecording& recording,
                         const vulkan::VulkanComputeKernel& kernel, float damping);
  Eigen::VectorXd ReadReducedOutput() const;
  SchurBackSubstitution ReadBackSubstitution() const;
  SchurComplementBlocks ReadBlocks() const;
  void AddSharedCorrections(SchurComplementBlocks* blocks) const;

  static constexpr std::size_t kLinearizationUse_ = 6;

  std::shared_ptr<vulkan::VulkanDevice> device_;
  VulkanLeastSquaresKernelSet kernels_;
  std::unique_ptr<Resources> resources_;
  Sizes sizes_;
  std::vector<std::uint32_t> camera_shared_;
  std::vector<std::uint32_t> shared_of_point_;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_SCHUR_COMPLEMENT_PASS_WITH_VULKAN_H_
