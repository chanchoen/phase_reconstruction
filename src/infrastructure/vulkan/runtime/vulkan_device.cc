#include "infrastructure/vulkan/runtime/vulkan_device.h"

#include <fstream>
#include <iterator>
#include <optional>
#include <string_view>
#include <system_error>
#include <utility>

#include "core/io/path/atomic_file_writer.h"
#include "infrastructure/platform/current_platform.h"

namespace phase::infrastructure::vulkan {

std::unique_ptr<VulkanDevice> VulkanDevice::Create(const VulkanDeviceOptions& options,
                                                   std::string* unavailable_reason) {
  std::unique_ptr<VulkanDeviceContext> context =
      VulkanDeviceContext::Create(options, unavailable_reason);
  if (context == nullptr) {
    return nullptr;
  }
  std::filesystem::path cache_path = PipelineCachePath(*context, options.pipeline_cache_name());
  const std::vector<std::uint8_t> cache_data = ReadPipelineCache(cache_path);
  return std::make_unique<VulkanDevice>(std::move(context), cache_data, std::move(cache_path));
}

VulkanDevice::VulkanDevice(std::unique_ptr<VulkanDeviceContext> context,
                           const std::vector<std::uint8_t>& pipeline_cache_data,
                           std::filesystem::path pipeline_cache_path)
    : context_(std::move(context)),
      allocator_(std::make_unique<VulkanAllocator>(*context_)),
      queues_(std::make_unique<VulkanQueueSet>(context_->handles())),
      pipeline_cache_(
          std::make_unique<VulkanPipelineCache>(context_->handles(), pipeline_cache_data)),
      deletion_queue_(std::make_unique<VulkanDeletionQueue>()),
      background_deletion_queue_(std::make_unique<VulkanDeletionQueue>()),
      pipeline_cache_path_(std::move(pipeline_cache_path)) {}

VulkanDevice::~VulkanDevice() {
  try {
    WaitIdle();
  } catch (...) {}
  static_cast<void>(SavePipelineCache());
  deletion_queue_->ReleaseAll();
  background_deletion_queue_->ReleaseAll();
}

void VulkanDevice::CollectRetired() {
  deletion_queue_->Collect(queues_->Get(VulkanQueueRole::kInteractive).CompletedValue());
  if (queues_->has_separate_background_queue()) {
    background_deletion_queue_->Collect(
        queues_->Get(VulkanQueueRole::kBackground).CompletedValue());
  }
}

void VulkanDevice::WaitIdle() const {
  queues_->WaitIdle();
}

std::filesystem::path VulkanDevice::PipelineCachePath(const VulkanDeviceContext& context,
                                                      const std::string& name) {
  if (name.empty()) {
    return {};
  }
  const std::optional<std::filesystem::path> user_cache =
      platform::current::UserCacheDirectoryReader::Run();
  if (!user_cache.has_value()) {
    return {};
  }
  static constexpr char kHexDigits[] = "0123456789abcdef";
  std::string uuid;
  for (const std::uint8_t byte : context.device().device_uuid()) {
    uuid.push_back(kHexDigits[byte >> kHexDigitBits_]);
    uuid.push_back(kHexDigits[byte & kHexDigitMask_]);
  }
  return *user_cache / ("vulkan_pipeline_cache_" + name + "_" + uuid + ".bin");
}

std::vector<std::uint8_t> VulkanDevice::ReadPipelineCache(const std::filesystem::path& path) {
  if (path.empty()) {
    return {};
  }
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    return {};
  }
  return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file),
                                   std::istreambuf_iterator<char>());
}

bool VulkanDevice::SavePipelineCache() const noexcept {
  if (pipeline_cache_path_.empty()) {
    return false;
  }
  try {
    const std::vector<std::uint8_t> data = pipeline_cache_->Data();
    if (data.empty()) {
      return false;
    }
    std::error_code error;
    std::filesystem::create_directories(pipeline_cache_path_.parent_path(), error);
    if (error) {
      return false;
    }
    const std::string_view contents(reinterpret_cast<const char*>(data.data()), data.size());
    return core::io::AtomicFileWriter::Run(pipeline_cache_path_, contents);
  } catch (...) {
    return false;
  }
}

VulkanDeviceContext& VulkanDevice::context() const {
  return *context_;
}

const std::string& VulkanDevice::device_name() const {
  return context_->device_name();
}

int VulkanDevice::validation_error_count() const {
  return context_->validation_error_count();
}

const VulkanDeviceHandles& VulkanDevice::handles() const {
  return context_->handles();
}

const VulkanAllocator& VulkanDevice::allocator() const {
  return *allocator_;
}

VulkanQueue& VulkanDevice::queue(VulkanQueueRole role) const {
  return queues_->Get(role);
}

VulkanQueueSet& VulkanDevice::queues() const {
  return *queues_;
}

VkPipelineCache VulkanDevice::pipeline_cache() const {
  return pipeline_cache_->cache();
}

std::vector<std::uint8_t> VulkanDevice::PipelineCacheData() const {
  return pipeline_cache_->Data();
}

const std::filesystem::path& VulkanDevice::pipeline_cache_path() const {
  return pipeline_cache_path_;
}

VulkanDeletionQueue& VulkanDevice::DeletionQueueFor(VulkanQueueRole role) const {
  return role == VulkanQueueRole::kBackground && queues_->has_separate_background_queue()
             ? *background_deletion_queue_
             : *deletion_queue_;
}

}  // namespace phase::infrastructure::vulkan
