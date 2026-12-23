#include "infrastructure/sfm/vulkan/schur_complement_pass_with_vulkan.h"

#include <algorithm>
#include <array>
#include <initializer_list>
#include <stdexcept>
#include <utility>

#include "infrastructure/vulkan/command/vulkan_frame_ring.h"
#include "infrastructure/vulkan/memory/vulkan_buffer.h"
#include "infrastructure/vulkan/memory/vulkan_buffer_pool.h"
#include "infrastructure/vulkan/memory/vulkan_staging_ring.h"

namespace phase::infrastructure::sfm {

std::size_t SchurComplementTopology::ObservationCount() const {
  return observation_cameras_.size();
}

std::size_t SchurComplementTopology::CameraCount() const {
  return camera_shared_.size();
}

std::size_t SchurComplementTopology::PointCount() const {
  return point_offsets_.empty() ? 0 : point_offsets_.size() - 1;
}

const std::vector<std::uint32_t>& SchurComplementTopology::observation_cameras() const {
  return observation_cameras_;
}

std::vector<std::uint32_t>& SchurComplementTopology::observation_cameras() {
  return observation_cameras_;
}

void SchurComplementTopology::set_observation_cameras(
    const std::vector<std::uint32_t>& observation_cameras) {
  observation_cameras_ = observation_cameras;
}

const std::vector<std::uint32_t>& SchurComplementTopology::observation_points() const {
  return observation_points_;
}

std::vector<std::uint32_t>& SchurComplementTopology::observation_points() {
  return observation_points_;
}

void SchurComplementTopology::set_observation_points(
    const std::vector<std::uint32_t>& observation_points) {
  observation_points_ = observation_points;
}

const std::vector<std::uint32_t>& SchurComplementTopology::point_offsets() const {
  return point_offsets_;
}

std::vector<std::uint32_t>& SchurComplementTopology::point_offsets() {
  return point_offsets_;
}

void SchurComplementTopology::set_point_offsets(const std::vector<std::uint32_t>& point_offsets) {
  point_offsets_ = point_offsets;
}

const std::vector<std::uint32_t>& SchurComplementTopology::camera_shared() const {
  return camera_shared_;
}

std::vector<std::uint32_t>& SchurComplementTopology::camera_shared() {
  return camera_shared_;
}

void SchurComplementTopology::set_camera_shared(const std::vector<std::uint32_t>& camera_shared) {
  camera_shared_ = camera_shared;
}

std::size_t SchurComplementTopology::shared_count() const {
  return shared_count_;
}

void SchurComplementTopology::set_shared_count(std::size_t shared_count) {
  shared_count_ = shared_count;
}

const Eigen::VectorXd& SchurComplementBlocks::gradient() const {
  return gradient_;
}

Eigen::VectorXd& SchurComplementBlocks::gradient() {
  return gradient_;
}

void SchurComplementBlocks::set_gradient(const Eigen::VectorXd& gradient) {
  gradient_ = gradient;
}

const Eigen::VectorXd& SchurComplementBlocks::right_hand_side() const {
  return right_hand_side_;
}

Eigen::VectorXd& SchurComplementBlocks::right_hand_side() {
  return right_hand_side_;
}

void SchurComplementBlocks::set_right_hand_side(const Eigen::VectorXd& right_hand_side) {
  right_hand_side_ = right_hand_side;
}

const Eigen::VectorXd& SchurComplementBlocks::diagonal() const {
  return diagonal_;
}

Eigen::VectorXd& SchurComplementBlocks::diagonal() {
  return diagonal_;
}

void SchurComplementBlocks::set_diagonal(const Eigen::VectorXd& diagonal) {
  diagonal_ = diagonal;
}

const std::vector<Eigen::MatrixXd>& SchurComplementBlocks::blocks() const {
  return blocks_;
}

std::vector<Eigen::MatrixXd>& SchurComplementBlocks::blocks() {
  return blocks_;
}

void SchurComplementBlocks::set_blocks(const std::vector<Eigen::MatrixXd>& blocks) {
  blocks_ = blocks;
}

const Eigen::Matrix<double, Eigen::Dynamic, 3>& SchurBackSubstitution::point_steps() const {
  return point_steps_;
}

Eigen::Matrix<double, Eigen::Dynamic, 3>& SchurBackSubstitution::point_steps() {
  return point_steps_;
}

void SchurBackSubstitution::set_point_steps(
    const Eigen::Matrix<double, Eigen::Dynamic, 3>& point_steps) {
  point_steps_ = point_steps;
}

double SchurBackSubstitution::predicted_decrease() const {
  return predicted_decrease_;
}

void SchurBackSubstitution::set_predicted_decrease(double predicted_decrease) {
  predicted_decrease_ = predicted_decrease;
}

struct SchurComplementPassWithVulkan::Resources {
  enum Slot : std::size_t {
    kObservationCameras,
    kObservationPoints,
    kPointOffsets,
    kCameraOffsets,
    kCameraObservations,
    kCameraShared,
    kLinearization,
    kPointBlocks,
    kCameraBlocks,
    kReducedInput,
    kPointProducts,
    kReducedOutput,
    kPointShared,
    kPointReadback,
    kCameraLinearization,
    kCameraChunks,
    kCameraChunkOffsets,
    kChunkSums,
    kFirstState,
    kSlotCount = kFirstState + kStateSlotCount_
  };

  static constexpr std::uint32_t kObservationCameraBinding_ = PHASE_SFM_OBSERVATION_CAMERA_BINDING;
  static constexpr std::uint32_t kObservationPointBinding_ = PHASE_SFM_OBSERVATION_POINT_BINDING;
  static constexpr std::uint32_t kPointOffsetBinding_ = PHASE_SFM_POINT_OFFSET_BINDING;
  static constexpr std::uint32_t kCameraOffsetBinding_ = PHASE_SFM_CAMERA_OFFSET_BINDING;
  static constexpr std::uint32_t kCameraObservationBinding_ = PHASE_SFM_CAMERA_OBSERVATION_BINDING;
  static constexpr std::uint32_t kCameraSharedBinding_ = PHASE_SFM_CAMERA_SHARED_BINDING;
  static constexpr std::uint32_t kLinearizationBinding_ = PHASE_SFM_LINEARIZATION_BINDING;
  static constexpr std::uint32_t kPointBlockBinding_ = PHASE_SFM_POINT_BLOCK_BINDING;
  static constexpr std::uint32_t kCameraBlockBinding_ = PHASE_SFM_CAMERA_BLOCK_BINDING;
  static constexpr std::uint32_t kReducedInputBinding_ = PHASE_SFM_REDUCED_INPUT_BINDING;
  static constexpr std::uint32_t kPointProductBinding_ = PHASE_SFM_POINT_PRODUCT_BINDING;
  static constexpr std::uint32_t kReducedOutputBinding_ = PHASE_SFM_REDUCED_OUTPUT_BINDING;
  static constexpr std::uint32_t kPointSharedBinding_ = PHASE_SFM_POINT_SHARED_BINDING;
  static constexpr std::uint32_t kCameraLinearizationBinding_ =
      PHASE_SFM_CAMERA_LINEARIZATION_BINDING;
  static constexpr std::uint32_t kCameraChunkBinding_ = PHASE_SFM_CAMERA_CHUNK_BINDING;
  static constexpr std::uint32_t kCameraChunkOffsetBinding_ = PHASE_SFM_CAMERA_CHUNK_OFFSET_BINDING;
  static constexpr std::uint32_t kFirstStateBinding_ = PHASE_SFM_FIRST_STATE_BINDING;
  static constexpr std::uint32_t kChunkSumBinding_ = PHASE_SFM_CHUNK_SUM_BINDING;

  static std::vector<vulkan::VulkanBufferPoolSlot> Slots() {
    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    const VkBufferUsageFlags resident =
        storage | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    std::vector<vulkan::VulkanBufferPoolSlot> slots(
        kSlotCount, {resident, vulkan::VulkanMemoryKind::kDeviceLocal});
    slots[kCameraBlocks] = {storage, vulkan::VulkanMemoryKind::kHostReadback};
    slots[kReducedOutput] = {storage, vulkan::VulkanMemoryKind::kHostReadback};
    slots[kPointShared] = {storage, vulkan::VulkanMemoryKind::kHostReadback};
    slots[kPointReadback] = {VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                             vulkan::VulkanMemoryKind::kHostReadback};
    return slots;
  }

  static std::vector<std::uint32_t> TopologyBindings(
      std::initializer_list<std::uint32_t> extra_bindings) {
    std::vector<std::uint32_t> bindings = {kObservationCameraBinding_, kObservationPointBinding_,
                                           kPointOffsetBinding_,       kCameraOffsetBinding_,
                                           kCameraObservationBinding_, kCameraSharedBinding_,
                                           kLinearizationBinding_,     kFirstStateBinding_};
    bindings.insert(bindings.end(), extra_bindings);
    return bindings;
  }

  static vulkan::VulkanComputeKernelDescription Description(
      const char* name, const vulkan::VulkanSpirv& spirv,
      const std::vector<std::uint32_t>& bindings) {
    return {name, spirv, bindings, sizeof(VulkanLeastSquaresConstants)};
  }

  Resources(vulkan::VulkanDevice& device, const VulkanLeastSquaresKernelSet& kernels)
      : linearize(device, Description("sfm_linearize", kernels.linearize(),
                                      {kObservationCameraBinding_, kObservationPointBinding_,
                                       kCameraSharedBinding_, kLinearizationBinding_,
                                       kFirstStateBinding_ + PHASE_SFM_CAMERA_STATE_SLOT,
                                       kFirstStateBinding_ + PHASE_SFM_POINT_STATE_SLOT,
                                       kFirstStateBinding_ + PHASE_SFM_SHARED_STATE_SLOT,
                                       kFirstStateBinding_ + PHASE_SFM_ERROR_STATE_SLOT})),
        point_blocks(device,
                     Description("sfm_point_blocks", kernels.point_blocks(),
                                 TopologyBindings({kPointBlockBinding_, kPointSharedBinding_}))),
        camera_blocks(device,
                      Description("sfm_camera_blocks", kernels.camera_blocks(),
                                  TopologyBindings({kPointBlockBinding_, kCameraBlockBinding_}))),
        schur_points(device,
                     Description("sfm_schur_points", kernels.schur_points(),
                                 TopologyBindings({kPointBlockBinding_, kReducedInputBinding_,
                                                   kPointProductBinding_}))),
        schur_camera_chunks(
            device,
            Description(
                "sfm_schur_camera_chunks", kernels.schur_camera_chunks(),
                {kObservationCameraBinding_, kObservationPointBinding_, kPointOffsetBinding_,
                 kCameraOffsetBinding_, kCameraObservationBinding_, kCameraSharedBinding_,
                 kCameraLinearizationBinding_, kFirstStateBinding_, kReducedInputBinding_,
                 kPointProductBinding_, kCameraChunkBinding_, kChunkSumBinding_})),
        schur_camera_sums(device, Description("sfm_schur_camera_sums", kernels.schur_camera_sums(),
                                              {kCameraChunkOffsetBinding_, kChunkSumBinding_,
                                               kReducedOutputBinding_})),
        camera_order(device, Description("sfm_camera_order", kernels.camera_order(),
                                         {kCameraObservationBinding_, kLinearizationBinding_,
                                          kCameraLinearizationBinding_})),
        back_substitution(device,
                          Description("sfm_back_substitution", kernels.back_substitution(),
                                      TopologyBindings({kPointBlockBinding_, kReducedInputBinding_,
                                                        kPointProductBinding_}))),
        buffers(device.allocator(), Slots(), "structure from motion"),
        frames(device.queue(), 1),
        uploads(device.allocator(), vulkan::VulkanMemoryKind::kHostUpload) {}

  vulkan::VulkanComputeKernel linearize;
  vulkan::VulkanComputeKernel point_blocks;
  vulkan::VulkanComputeKernel camera_blocks;
  vulkan::VulkanComputeKernel schur_points;
  vulkan::VulkanComputeKernel schur_camera_chunks;
  vulkan::VulkanComputeKernel schur_camera_sums;
  vulkan::VulkanComputeKernel camera_order;
  vulkan::VulkanComputeKernel back_substitution;
  vulkan::VulkanBufferPool buffers;
  vulkan::VulkanFrameRing frames;
  vulkan::VulkanStagingRing uploads;
  vulkan::VulkanBuffer* slots[kSlotCount] = {};
};

SchurComplementPassWithVulkan::SchurComplementPassWithVulkan(
    std::shared_ptr<vulkan::VulkanDevice> device, const VulkanLeastSquaresKernelSet& kernels)
    : device_(std::move(device)), kernels_(kernels) {
  if (device_ == nullptr) {
    throw std::invalid_argument("The structure from motion passes need a Vulkan device.");
  }
  resources_ = std::make_unique<Resources>(*device_, kernels_);
  const std::uint32_t camera_size = kernels_.camera_size();
  const std::uint32_t shared_size = kernels_.shared_size();
  sizes_.camera_record_size =
      PHASE_SFM_CAMERA_VECTOR_COUNT * camera_size + camera_size * camera_size +
      PHASE_SFM_SHARED_VECTOR_COUNT * shared_size + shared_size * shared_size;
  sizes_.reduced_output_size = camera_size + shared_size;
}

SchurComplementPassWithVulkan::~SchurComplementPassWithVulkan() {
  try {
    resources_->frames.WaitAll();
  } catch (...) {}
}

void SchurComplementPassWithVulkan::SetTopology(const SchurComplementTopology& topology) {
  ValidateTopology(topology);
  sizes_.observation_count = static_cast<std::uint32_t>(topology.ObservationCount());
  sizes_.camera_count = static_cast<std::uint32_t>(topology.CameraCount());
  sizes_.point_count = static_cast<std::uint32_t>(topology.PointCount());
  sizes_.shared_count = static_cast<std::uint32_t>(topology.shared_count());
  camera_shared_ = topology.camera_shared();
  shared_of_point_ = CalculateSharedOfPoint(topology);
  UploadTopology(topology);
}

void SchurComplementPassWithVulkan::ValidateTopology(const SchurComplementTopology& topology) {
  const std::size_t observation_count = topology.ObservationCount();
  if (topology.observation_points().size() != observation_count ||
      topology.point_offsets().empty() || topology.point_offsets().back() != observation_count ||
      topology.shared_count() == 0 || topology.CameraCount() == 0) {
    throw std::invalid_argument("The structure from motion topology is inconsistent.");
  }
  for (const std::uint32_t camera : topology.observation_cameras()) {
    if (camera >= topology.CameraCount()) {
      throw std::invalid_argument("An observation names a camera outside the topology.");
    }
  }
  for (const std::uint32_t point : topology.observation_points()) {
    if (point >= topology.PointCount()) {
      throw std::invalid_argument("An observation names a point outside the topology.");
    }
  }
  for (const std::uint32_t shared : topology.camera_shared()) {
    if (shared >= topology.shared_count()) {
      throw std::invalid_argument("A camera names a shared block outside the topology.");
    }
  }
}

std::vector<std::uint32_t> SchurComplementPassWithVulkan::CalculateSharedOfPoint(
    const SchurComplementTopology& topology) {
  const std::vector<std::uint32_t>& point_offsets = topology.point_offsets();
  std::vector<std::uint32_t> shared_of_point(topology.PointCount(), 0);
  for (std::size_t point = 0; point < shared_of_point.size(); ++point) {
    if (point_offsets[point] < point_offsets[point + 1]) {
      shared_of_point[point] =
          topology.camera_shared()[topology.observation_cameras()[point_offsets[point]]];
    }
  }
  return shared_of_point;
}

void SchurComplementPassWithVulkan::UploadTopology(const SchurComplementTopology& topology) {
  const std::vector<std::uint32_t> camera_offsets = CalculateCameraOffsets(topology);
  const std::vector<std::uint32_t> camera_observations =
      CalculateCameraObservations(topology, camera_offsets);
  const CameraChunks camera_chunks = CalculateCameraChunks(camera_offsets);
  sizes_.chunk_count = camera_chunks.offsets.back();
  AcquireTopologyBuffers(camera_chunks);
  Resources& resources = *resources_;
  const std::size_t word_bytes = sizeof(std::uint32_t);
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  recording.Upload(*resources.slots[Resources::kObservationCameras],
                   topology.observation_cameras().data(),
                   topology.observation_cameras().size() * word_bytes);
  recording.Upload(*resources.slots[Resources::kObservationPoints],
                   topology.observation_points().data(),
                   topology.observation_points().size() * word_bytes);
  recording.Upload(*resources.slots[Resources::kPointOffsets], topology.point_offsets().data(),
                   topology.point_offsets().size() * word_bytes);
  recording.Upload(*resources.slots[Resources::kCameraOffsets], camera_offsets.data(),
                   camera_offsets.size() * word_bytes);
  recording.Upload(*resources.slots[Resources::kCameraObservations], camera_observations.data(),
                   camera_observations.size() * word_bytes);
  recording.Upload(*resources.slots[Resources::kCameraShared], camera_shared_.data(),
                   camera_shared_.size() * word_bytes);
  recording.Upload(*resources.slots[Resources::kCameraChunks], camera_chunks.chunks.data(),
                   camera_chunks.chunks.size() * sizeof(GpuCameraChunk));
  recording.Upload(*resources.slots[Resources::kCameraChunkOffsets], camera_chunks.offsets.data(),
                   camera_chunks.offsets.size() * word_bytes);
  recording.SubmitAndWait();
}

std::vector<std::uint32_t> SchurComplementPassWithVulkan::CalculateCameraOffsets(
    const SchurComplementTopology& topology) const {
  std::vector<std::uint32_t> camera_offsets(sizes_.camera_count + 1, 0);
  for (const std::uint32_t camera : topology.observation_cameras()) {
    ++camera_offsets[camera + 1];
  }
  for (std::uint32_t camera = 0; camera < sizes_.camera_count; ++camera) {
    camera_offsets[camera + 1] += camera_offsets[camera];
  }
  return camera_offsets;
}

std::vector<std::uint32_t> SchurComplementPassWithVulkan::CalculateCameraObservations(
    const SchurComplementTopology& topology,
    const std::vector<std::uint32_t>& camera_offsets) const {
  std::vector<std::uint32_t> camera_observations(sizes_.observation_count);
  std::vector<std::uint32_t> next(camera_offsets.begin(), camera_offsets.end() - 1);
  for (std::uint32_t observation = 0; observation < sizes_.observation_count; ++observation) {
    camera_observations[next[topology.observation_cameras()[observation]]++] = observation;
  }
  return camera_observations;
}

SchurComplementPassWithVulkan::CameraChunks SchurComplementPassWithVulkan::CalculateCameraChunks(
    const std::vector<std::uint32_t>& camera_offsets) const {
  CameraChunks camera_chunks;
  camera_chunks.offsets.assign(sizes_.camera_count + 1, 0);
  for (std::uint32_t camera = 0; camera < sizes_.camera_count; ++camera) {
    for (std::uint32_t slot = camera_offsets[camera]; slot < camera_offsets[camera + 1];
         slot += SparseLeastSquaresKernels::kCameraChunkSize_) {
      GpuCameraChunk chunk;
      chunk.first_slot = slot;
      chunk.camera = camera;
      camera_chunks.chunks.push_back(chunk);
    }
    camera_chunks.offsets[camera + 1] = static_cast<std::uint32_t>(camera_chunks.chunks.size());
  }
  GpuCameraChunk end;
  end.first_slot = sizes_.observation_count;
  camera_chunks.chunks.push_back(end);
  return camera_chunks;
}

void SchurComplementPassWithVulkan::AcquireTopologyBuffers(const CameraChunks& camera_chunks) {
  const std::size_t word_bytes = sizeof(std::uint32_t);
  const std::size_t float_bytes = sizeof(float);
  const std::size_t shared_size = kernels_.shared_size();
  std::array<std::size_t, Resources::kFirstState> byte_counts{};
  byte_counts[Resources::kObservationCameras] = sizes_.observation_count * word_bytes;
  byte_counts[Resources::kObservationPoints] = sizes_.observation_count * word_bytes;
  byte_counts[Resources::kPointOffsets] = (sizes_.point_count + 1) * word_bytes;
  byte_counts[Resources::kCameraOffsets] = (sizes_.camera_count + 1) * word_bytes;
  byte_counts[Resources::kCameraObservations] = sizes_.observation_count * word_bytes;
  byte_counts[Resources::kCameraShared] = sizes_.camera_count * word_bytes;
  byte_counts[Resources::kLinearization] =
      sizes_.observation_count * kernels_.linearization_size() * float_bytes;
  byte_counts[Resources::kPointBlocks] = sizes_.point_count * sizeof(GpuPointBlock);
  byte_counts[Resources::kCameraBlocks] =
      sizes_.camera_count * sizes_.camera_record_size * float_bytes;
  byte_counts[Resources::kReducedInput] = ReducedSize() * float_bytes;
  byte_counts[Resources::kPointProducts] = sizes_.point_count * sizeof(GpuPointProduct);
  byte_counts[Resources::kReducedOutput] =
      sizes_.camera_count * sizes_.reduced_output_size * float_bytes;
  byte_counts[Resources::kPointShared] =
      sizes_.point_count * shared_size * shared_size * float_bytes;
  byte_counts[Resources::kPointReadback] = sizes_.point_count * sizeof(GpuPointProduct);
  byte_counts[Resources::kCameraLinearization] =
      sizes_.observation_count * kernels_.linearization_size() * float_bytes;
  byte_counts[Resources::kCameraChunks] = camera_chunks.chunks.size() * sizeof(GpuCameraChunk);
  byte_counts[Resources::kCameraChunkOffsets] = camera_chunks.offsets.size() * word_bytes;
  byte_counts[Resources::kChunkSums] =
      std::max<std::size_t>(sizes_.chunk_count, 1) * sizes_.reduced_output_size * float_bytes;
  Resources& resources = *resources_;
  for (std::size_t slot = 0; slot < Resources::kFirstState; ++slot) {
    resources.slots[slot] = &resources.buffers.Acquire(slot, byte_counts[slot]);
  }
}

void SchurComplementPassWithVulkan::UploadStateBytes(std::size_t slot, const void* values,
                                                     std::size_t byte_count) {
  if (slot >= kStateSlotCount_ || byte_count == 0) {
    throw std::invalid_argument("The structure from motion state slot is out of range or empty.");
  }
  Resources& resources = *resources_;
  vulkan::VulkanBuffer& buffer =
      resources.buffers.Acquire(Resources::kFirstState + slot, byte_count);
  resources.slots[Resources::kFirstState + slot] = &buffer;
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  recording.Upload(buffer, values, byte_count);
  recording.SubmitAndWait();
}

void SchurComplementPassWithVulkan::Linearize(float huber_scale) {
  Resources& resources = *resources_;
  using Access = vulkan::VulkanResourceAccess;
  VulkanLeastSquaresConstants constants = CalculateConstants(sizes_.observation_count, 0.0f);
  constants.huber_scale = huber_scale;
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  recording.Dispatch(
      resources.linearize,
      {{resources.slots[Resources::kObservationCameras], Access::kComputeRead},
       {resources.slots[Resources::kObservationPoints], Access::kComputeRead},
       {resources.slots[Resources::kCameraShared], Access::kComputeRead},
       {resources.slots[Resources::kLinearization], Access::kComputeWrite},
       {resources.slots[Resources::kFirstState + PHASE_SFM_CAMERA_STATE_SLOT],
        Access::kComputeRead},
       {resources.slots[Resources::kFirstState + PHASE_SFM_POINT_STATE_SLOT], Access::kComputeRead},
       {resources.slots[Resources::kFirstState + PHASE_SFM_SHARED_STATE_SLOT],
        Access::kComputeRead},
       {resources.slots[Resources::kFirstState + PHASE_SFM_ERROR_STATE_SLOT],
        Access::kComputeRead}},
      &constants, sizeof(constants),
      vulkan::VulkanComputePipeline::GroupCount(
          sizes_.observation_count, SparseLeastSquaresKernels::kObservationWorkgroupSize_));
  recording.Dispatch(
      resources.camera_order,
      {{resources.slots[Resources::kCameraObservations], Access::kComputeRead},
       {resources.slots[Resources::kLinearization], Access::kComputeRead},
       {resources.slots[Resources::kCameraLinearization], Access::kComputeWrite}},
      &constants, sizeof(constants),
      vulkan::VulkanComputePipeline::GroupCount(
          sizes_.observation_count, SparseLeastSquaresKernels::kObservationWorkgroupSize_));
  recording.SubmitAndWait();
}

SchurComplementBlocks SchurComplementPassWithVulkan::CalculateBlocks(float damping) {
  Resources& resources = *resources_;
  using Access = vulkan::VulkanResourceAccess;
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  std::vector<vulkan::VulkanBufferUse> point_buffers = CalculateTopologyBufferUses();
  point_buffers.push_back({resources.slots[Resources::kPointBlocks], Access::kComputeWrite});
  point_buffers.push_back({resources.slots[Resources::kPointShared], Access::kComputeWrite});
  const VulkanLeastSquaresConstants point_constants =
      CalculateConstants(sizes_.point_count, damping);
  recording.Dispatch(resources.point_blocks, point_buffers, &point_constants,
                     sizeof(point_constants),
                     vulkan::VulkanComputePipeline::GroupCount(
                         sizes_.point_count, SparseLeastSquaresKernels::kPointWorkgroupSize_));
  std::vector<vulkan::VulkanBufferUse> camera_buffers = CalculateTopologyBufferUses();
  camera_buffers.push_back({resources.slots[Resources::kPointBlocks], Access::kComputeRead});
  camera_buffers.push_back({resources.slots[Resources::kCameraBlocks], Access::kComputeWrite});
  const VulkanLeastSquaresConstants camera_constants =
      CalculateConstants(sizes_.camera_count, damping);
  recording.Dispatch(resources.camera_blocks, camera_buffers, &camera_constants,
                     sizeof(camera_constants),
                     vulkan::VulkanComputePipeline::GroupCount(
                         sizes_.camera_count, SparseLeastSquaresKernels::kCameraWorkgroupSize_));
  recording.MakeHostReadable(*resources.slots[Resources::kCameraBlocks]);
  recording.MakeHostReadable(*resources.slots[Resources::kPointShared]);
  recording.SubmitAndWait();
  SchurComplementBlocks blocks = ReadBlocks();
  AddSharedCorrections(&blocks);
  return blocks;
}

Eigen::VectorXd SchurComplementPassWithVulkan::ApplySchurComplement(const Eigen::VectorXd& input,
                                                                    float damping) {
  Resources& resources = *resources_;
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  UploadReducedInput(recording, input);
  DispatchPointPass(recording, resources.schur_points, damping);
  DispatchCameraPasses(recording, damping);
  recording.MakeHostReadable(*resources.slots[Resources::kReducedOutput]);
  recording.SubmitAndWait();
  return ReadReducedOutput();
}

SchurBackSubstitution SchurComplementPassWithVulkan::BackSubstitute(const Eigen::VectorXd& step,
                                                                    float damping) {
  Resources& resources = *resources_;
  vulkan::VulkanComputeRecording recording(*device_, resources.frames, resources.uploads);
  UploadReducedInput(recording, step);
  DispatchPointPass(recording, resources.back_substitution, damping);
  recording.PrepareHostRead(*resources.slots[Resources::kPointProducts],
                            *resources.slots[Resources::kPointReadback],
                            static_cast<std::size_t>(sizes_.point_count) * sizeof(GpuPointProduct));
  recording.SubmitAndWait();
  return ReadBackSubstitution();
}

std::size_t SchurComplementPassWithVulkan::ReducedSize() const {
  return static_cast<std::size_t>(sizes_.camera_count) * kernels_.camera_size() +
         static_cast<std::size_t>(sizes_.shared_count) * kernels_.shared_size();
}

VulkanLeastSquaresConstants SchurComplementPassWithVulkan::CalculateConstants(
    std::uint32_t item_count, float damping) const {
  VulkanLeastSquaresConstants constants;
  constants.item_count = item_count;
  constants.camera_count = sizes_.camera_count;
  constants.damping = damping;
  return constants;
}

std::vector<vulkan::VulkanBufferUse> SchurComplementPassWithVulkan::CalculateTopologyBufferUses()
    const {
  const Resources& resources = *resources_;
  using Access = vulkan::VulkanResourceAccess;
  return {{resources.slots[Resources::kObservationCameras], Access::kComputeRead},
          {resources.slots[Resources::kObservationPoints], Access::kComputeRead},
          {resources.slots[Resources::kPointOffsets], Access::kComputeRead},
          {resources.slots[Resources::kCameraOffsets], Access::kComputeRead},
          {resources.slots[Resources::kCameraObservations], Access::kComputeRead},
          {resources.slots[Resources::kCameraShared], Access::kComputeRead},
          {resources.slots[Resources::kLinearization], Access::kComputeRead},
          {resources.slots[Resources::kFirstState], Access::kComputeRead}};
}

void SchurComplementPassWithVulkan::UploadReducedInput(vulkan::VulkanComputeRecording& recording,
                                                       const Eigen::VectorXd& input) {
  if (static_cast<std::size_t>(input.size()) != ReducedSize()) {
    throw std::invalid_argument("The reduced vector does not match the topology.");
  }
  const Eigen::VectorXf values = input.cast<float>();
  recording.Upload(*resources_->slots[Resources::kReducedInput], values.data(),
                   static_cast<std::size_t>(values.size()) * sizeof(float));
}

void SchurComplementPassWithVulkan::DispatchCameraPasses(vulkan::VulkanComputeRecording& recording,
                                                         float damping) {
  const Resources& resources = *resources_;
  using Access = vulkan::VulkanResourceAccess;
  std::vector<vulkan::VulkanBufferUse> chunk_buffers = CalculateTopologyBufferUses();
  chunk_buffers[kLinearizationUse_] = {resources.slots[Resources::kCameraLinearization],
                                       Access::kComputeRead};
  chunk_buffers.push_back({resources.slots[Resources::kReducedInput], Access::kComputeRead});
  chunk_buffers.push_back({resources.slots[Resources::kPointProducts], Access::kComputeRead});
  chunk_buffers.push_back({resources.slots[Resources::kCameraChunks], Access::kComputeRead});
  chunk_buffers.push_back({resources.slots[Resources::kChunkSums], Access::kComputeWrite});
  const VulkanLeastSquaresConstants chunk_constants =
      CalculateConstants(sizes_.chunk_count, damping);
  recording.Dispatch(
      resources.schur_camera_chunks, chunk_buffers, &chunk_constants, sizeof(chunk_constants),
      vulkan::VulkanComputePipeline::GroupCount(
          sizes_.chunk_count, SparseLeastSquaresKernels::kCameraChunkWorkgroupSize_));
  const VulkanLeastSquaresConstants camera_constants =
      CalculateConstants(sizes_.camera_count, damping);
  recording.Dispatch(resources.schur_camera_sums,
                     {{resources.slots[Resources::kCameraChunkOffsets], Access::kComputeRead},
                      {resources.slots[Resources::kChunkSums], Access::kComputeRead},
                      {resources.slots[Resources::kReducedOutput], Access::kComputeWrite}},
                     &camera_constants, sizeof(camera_constants),
                     vulkan::VulkanComputePipeline::GroupCount(
                         sizes_.camera_count, SparseLeastSquaresKernels::kCameraWorkgroupSize_));
}

void SchurComplementPassWithVulkan::DispatchPointPass(vulkan::VulkanComputeRecording& recording,
                                                      const vulkan::VulkanComputeKernel& kernel,
                                                      float damping) {
  const Resources& resources = *resources_;
  using Access = vulkan::VulkanResourceAccess;
  std::vector<vulkan::VulkanBufferUse> buffers = CalculateTopologyBufferUses();
  buffers.push_back({resources.slots[Resources::kPointBlocks], Access::kComputeRead});
  buffers.push_back({resources.slots[Resources::kReducedInput], Access::kComputeRead});
  buffers.push_back({resources.slots[Resources::kPointProducts], Access::kComputeWrite});
  const VulkanLeastSquaresConstants constants = CalculateConstants(sizes_.point_count, damping);
  recording.Dispatch(kernel, buffers, &constants, sizeof(constants),
                     vulkan::VulkanComputePipeline::GroupCount(
                         sizes_.point_count, SparseLeastSquaresKernels::kPointWorkgroupSize_));
}

Eigen::VectorXd SchurComplementPassWithVulkan::ReadReducedOutput() const {
  const std::uint32_t camera_size = kernels_.camera_size();
  const std::uint32_t shared_size = kernels_.shared_size();
  std::vector<float> records(static_cast<std::size_t>(sizes_.camera_count) *
                             sizes_.reduced_output_size);
  resources_->slots[Resources::kReducedOutput]->Read(records.data(),
                                                     records.size() * sizeof(float));
  Eigen::VectorXd output = Eigen::VectorXd::Zero(static_cast<Eigen::Index>(ReducedSize()));
  const std::size_t shared_offset = static_cast<std::size_t>(sizes_.camera_count) * camera_size;
  for (std::uint32_t camera = 0; camera < sizes_.camera_count; ++camera) {
    const float* record =
        records.data() + static_cast<std::size_t>(camera) * sizes_.reduced_output_size;
    for (std::uint32_t column = 0; column < camera_size; ++column) {
      output(static_cast<Eigen::Index>(camera * camera_size + column)) = record[column];
    }
    for (std::uint32_t column = 0; column < shared_size; ++column) {
      output(static_cast<Eigen::Index>(shared_offset + camera_shared_[camera] * shared_size +
                                       column)) += record[camera_size + column];
    }
  }
  return output;
}

SchurBackSubstitution SchurComplementPassWithVulkan::ReadBackSubstitution() const {
  std::vector<GpuPointProduct> products(sizes_.point_count);
  resources_->slots[Resources::kPointReadback]->Read(products.data(),
                                                     products.size() * sizeof(GpuPointProduct));
  SchurBackSubstitution result;
  result.point_steps().resize(sizes_.point_count, 3);
  double predicted_decrease = 0.0;
  for (std::uint32_t point = 0; point < sizes_.point_count; ++point) {
    const GpuPointProduct& product = products[point];
    result.point_steps().row(point) =
        Eigen::RowVector3d(product.product[0], product.product[1], product.product[2]);
    predicted_decrease += static_cast<double>(product.predicted_decrease);
  }
  result.set_predicted_decrease(predicted_decrease);
  return result;
}

SchurComplementBlocks SchurComplementPassWithVulkan::ReadBlocks() const {
  const std::uint32_t camera_size = kernels_.camera_size();
  const std::uint32_t shared_size = kernels_.shared_size();
  const std::uint32_t gradient_offset = PHASE_SFM_CAMERA_GRADIENT_VECTOR * camera_size;
  const std::uint32_t right_hand_side_offset =
      PHASE_SFM_CAMERA_RIGHT_HAND_SIDE_VECTOR * camera_size;
  const std::uint32_t diagonal_offset = PHASE_SFM_CAMERA_DIAGONAL_VECTOR * camera_size;
  const std::uint32_t block_offset = PHASE_SFM_CAMERA_VECTOR_COUNT * camera_size;
  const std::uint32_t shared_record_offset = block_offset + camera_size * camera_size;
  const std::uint32_t shared_gradient_offset = PHASE_SFM_SHARED_GRADIENT_VECTOR * shared_size;
  const std::uint32_t shared_right_hand_side_offset =
      PHASE_SFM_SHARED_RIGHT_HAND_SIDE_VECTOR * shared_size;
  const std::uint32_t shared_block_offset = PHASE_SFM_SHARED_VECTOR_COUNT * shared_size;
  std::vector<float> records(static_cast<std::size_t>(sizes_.camera_count) *
                             sizes_.camera_record_size);
  resources_->slots[Resources::kCameraBlocks]->Read(records.data(), records.size() * sizeof(float));
  const Eigen::Index reduced_size = static_cast<Eigen::Index>(ReducedSize());
  const Eigen::Index shared_offset = static_cast<Eigen::Index>(sizes_.camera_count) * camera_size;
  SchurComplementBlocks blocks;
  blocks.gradient() = Eigen::VectorXd::Zero(reduced_size);
  blocks.right_hand_side() = Eigen::VectorXd::Zero(reduced_size);
  blocks.diagonal() = Eigen::VectorXd::Zero(reduced_size);
  blocks.blocks().assign(sizes_.camera_count, Eigen::MatrixXd::Zero(camera_size, camera_size));
  blocks.blocks().resize(sizes_.camera_count + sizes_.shared_count,
                         Eigen::MatrixXd::Zero(shared_size, shared_size));
  for (std::uint32_t camera = 0; camera < sizes_.camera_count; ++camera) {
    const float* record =
        records.data() + static_cast<std::size_t>(camera) * sizes_.camera_record_size;
    const Eigen::Index offset = static_cast<Eigen::Index>(camera) * camera_size;
    for (std::uint32_t column = 0; column < camera_size; ++column) {
      blocks.gradient()(offset + column) = record[gradient_offset + column];
      blocks.right_hand_side()(offset + column) = record[right_hand_side_offset + column];
      blocks.diagonal()(offset + column) = record[diagonal_offset + column];
      for (std::uint32_t other = 0; other < camera_size; ++other) {
        blocks.blocks()[camera](column, other) =
            record[block_offset + column * camera_size + other];
      }
    }
    const float* shared_record = record + shared_record_offset;
    const std::uint32_t shared = camera_shared_[camera];
    const Eigen::Index shared_base =
        shared_offset + static_cast<Eigen::Index>(shared) * shared_size;
    Eigen::MatrixXd& shared_block = blocks.blocks()[sizes_.camera_count + shared];
    for (std::uint32_t column = 0; column < shared_size; ++column) {
      blocks.gradient()(shared_base + column) += shared_record[shared_gradient_offset + column];
      blocks.right_hand_side()(shared_base + column) +=
          shared_record[shared_right_hand_side_offset + column];
      for (std::uint32_t other = 0; other < shared_size; ++other) {
        shared_block(column, other) +=
            shared_record[shared_block_offset + column * shared_size + other];
      }
    }
  }
  for (std::uint32_t shared = 0; shared < sizes_.shared_count; ++shared) {
    blocks.diagonal().segment(shared_offset + static_cast<Eigen::Index>(shared) * shared_size,
                              shared_size) =
        blocks.blocks()[sizes_.camera_count + shared].diagonal();
  }
  return blocks;
}

void SchurComplementPassWithVulkan::AddSharedCorrections(SchurComplementBlocks* blocks) const {
  const std::uint32_t shared_size = kernels_.shared_size();
  const std::size_t correction_size = static_cast<std::size_t>(shared_size) * shared_size;
  std::vector<float> corrections(static_cast<std::size_t>(sizes_.point_count) * correction_size);
  resources_->slots[Resources::kPointShared]->Read(corrections.data(),
                                                   corrections.size() * sizeof(float));
  for (std::uint32_t point = 0; point < sizes_.point_count; ++point) {
    Eigen::MatrixXd& shared_block = blocks->blocks()[sizes_.camera_count + shared_of_point_[point]];
    const float* correction =
        corrections.data() + static_cast<std::size_t>(point) * correction_size;
    for (std::uint32_t column = 0; column < shared_size; ++column) {
      for (std::uint32_t other = 0; other < shared_size; ++other) {
        shared_block(column, other) -=
            static_cast<double>(correction[column * shared_size + other]);
      }
    }
  }
}

}  // namespace phase::infrastructure::sfm
