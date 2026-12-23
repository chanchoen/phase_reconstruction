#ifndef INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_CONTEXT_H_
#define INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_CONTEXT_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "wrapped_external/vulkan_include.h"

namespace phase::infrastructure::vulkan {

class VulkanLibraryAccessor;
class VulkanValidationLog;
class VulkanDeviceCandidate;
class VulkanDeviceHandles;
struct VulkanGlobalFunctions;
class VulkanInstanceExtensionSelection;

enum class VulkanDeviceType { kOther, kIntegratedGpu, kDiscreteGpu, kVirtualGpu, kCpu };

class VulkanDeviceDescription {
 public:
  const std::string& name() const;
  void set_name(const std::string& name);
  VulkanDeviceType type() const;
  void set_type(VulkanDeviceType type);
  std::uint32_t api_version() const;
  void set_api_version(std::uint32_t api_version);
  std::uint32_t subgroup_size() const;
  void set_subgroup_size(std::uint32_t subgroup_size);
  const std::array<std::uint8_t, VK_UUID_SIZE>& device_uuid() const;
  std::array<std::uint8_t, VK_UUID_SIZE>& device_uuid();
  void set_device_uuid(const std::array<std::uint8_t, VK_UUID_SIZE>& device_uuid);
  const std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& adapter_luid() const;
  std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& adapter_luid();
  void set_adapter_luid(const std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& adapter_luid);
  const std::string& unsuitable_reason() const;
  void set_unsuitable_reason(const std::string& unsuitable_reason);

 private:
  std::string name_;
  VulkanDeviceType type_ = VulkanDeviceType::kOther;
  std::uint32_t api_version_ = 0;
  std::uint32_t subgroup_size_ = 0;
  std::array<std::uint8_t, VK_UUID_SIZE> device_uuid_{};
  std::optional<std::array<std::uint8_t, VK_LUID_SIZE>> adapter_luid_;
  std::string unsuitable_reason_;
};

class VulkanDeviceOptions {
 public:
  const std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& adapter_luid() const;
  std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& adapter_luid();
  void set_adapter_luid(const std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& adapter_luid);
  const std::optional<std::array<std::uint8_t, VK_UUID_SIZE>>& device_uuid() const;
  std::optional<std::array<std::uint8_t, VK_UUID_SIZE>>& device_uuid();
  void set_device_uuid(const std::optional<std::array<std::uint8_t, VK_UUID_SIZE>>& device_uuid);
  bool enable_validation() const;
  void set_enable_validation(bool enable_validation);
  const std::shared_ptr<VulkanValidationLog>& validation_log() const;
  void set_validation_log(std::shared_ptr<VulkanValidationLog> validation_log);
  const std::string& pipeline_cache_name() const;
  void set_pipeline_cache_name(const std::string& pipeline_cache_name);
  bool uses_metal_argument_buffers() const;
  void set_uses_metal_argument_buffers(bool uses_metal_argument_buffers);
  const std::vector<std::string>& runtime_library_names() const;
  std::vector<std::string>& runtime_library_names();
  void set_runtime_library_names(const std::vector<std::string>& runtime_library_names);
  const std::vector<std::string>& optional_instance_extensions() const;
  std::vector<std::string>& optional_instance_extensions();
  void set_optional_instance_extensions(
      const std::vector<std::string>& optional_instance_extensions);
  const std::vector<std::string>& optional_device_extensions() const;
  std::vector<std::string>& optional_device_extensions();
  void set_optional_device_extensions(const std::vector<std::string>& optional_device_extensions);

 private:
  std::optional<std::array<std::uint8_t, VK_LUID_SIZE>> adapter_luid_;
  std::optional<std::array<std::uint8_t, VK_UUID_SIZE>> device_uuid_;
  bool enable_validation_ = false;
  std::shared_ptr<VulkanValidationLog> validation_log_;
  std::string pipeline_cache_name_;
  bool uses_metal_argument_buffers_ = true;
  std::vector<std::string> runtime_library_names_;
  std::vector<std::string> optional_instance_extensions_;
  std::vector<std::string> optional_device_extensions_;
};

class VulkanDeviceContext {
 public:
  static std::unique_ptr<VulkanDeviceContext> Create(const VulkanDeviceOptions& options,
                                                     std::string* unavailable_reason = nullptr);

  static std::vector<VulkanDeviceDescription> AvailableDevices(
      std::string* unavailable_reason = nullptr);

  ~VulkanDeviceContext();
  VulkanDeviceContext(const VulkanDeviceContext&) = delete;
  VulkanDeviceContext& operator=(const VulkanDeviceContext&) = delete;

  const VulkanDeviceDescription& device() const;
  const std::string& device_name() const;
  const VulkanDeviceHandles& handles() const;

  bool has_instance_extension(const std::string& name) const;
  bool has_device_extension(const std::string& name) const;

  bool validation_enabled() const;
  int validation_error_count() const;
  std::vector<std::string> validation_errors() const;

 private:
  explicit VulkanDeviceContext(std::unique_ptr<VulkanLibraryAccessor> library);

  static std::nullptr_t ReportUnavailable(std::string* unavailable_reason,
                                          const std::string& reason);
  static std::unique_ptr<VulkanDeviceContext> OpenInstance(const VulkanDeviceOptions& options,
                                                           std::string* unavailable_reason);
  static std::string FindLoaderFailure(const VulkanGlobalFunctions& functions);
  static VulkanInstanceExtensionSelection SelectInstanceExtensions(
      const VulkanDeviceHandles& handles, const VulkanDeviceOptions& options,
      PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address);
  static std::string LoadInstanceFunctions(VulkanDeviceHandles* handles);
  static const VulkanDeviceCandidate* SelectCandidate(
      const std::vector<VulkanDeviceCandidate>& candidates, const VulkanDeviceOptions& options,
      std::string* unavailable_reason);
  void CreateLogicalDevice(const VulkanDeviceCandidate& candidate,
                           const VulkanDeviceOptions& options);

  static std::mutex instance_mutex_;

  std::unique_ptr<VulkanLibraryAccessor> library_;
  std::shared_ptr<VulkanValidationLog> validation_log_;
  std::unique_ptr<VulkanDeviceHandles> handles_;
  VulkanDeviceDescription device_;
  std::vector<std::string> instance_extensions_;
  std::vector<std::string> device_extensions_;
};

}  // namespace phase::infrastructure::vulkan

#endif  // INFRASTRUCTURE_VULKAN_DEVICE_VULKAN_DEVICE_CONTEXT_H_
