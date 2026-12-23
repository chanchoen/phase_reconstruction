#include "infrastructure/vulkan/device/vulkan_device_context.h"

#include <algorithm>
#include <optional>
#include <utility>

#include "infrastructure/vulkan/device/vulkan_device_candidate_enumerator.h"
#include "infrastructure/vulkan/device/vulkan_device_handles.h"
#include "infrastructure/vulkan/device/vulkan_device_selection_calculator.h"
#include "infrastructure/vulkan/device/vulkan_extension_enumerator.h"
#include "infrastructure/vulkan/device/vulkan_function_loader.h"
#include "infrastructure/vulkan/device/vulkan_instance_creator.h"
#include "infrastructure/vulkan/device/vulkan_instance_extension_calculator.h"
#include "infrastructure/vulkan/device/vulkan_instance_layer_settings.h"
#include "infrastructure/vulkan/device/vulkan_logical_device_creator.h"
#include "infrastructure/vulkan/device/vulkan_result_name_converter.h"
#include "infrastructure/vulkan/device/vulkan_result_validator.h"
#include "infrastructure/vulkan/device/vulkan_validation_log.h"
#include "infrastructure/vulkan/loader/vulkan_library_accessor.h"

namespace phase::infrastructure::vulkan {

std::mutex VulkanDeviceContext::instance_mutex_;

std::unique_ptr<VulkanDeviceContext> VulkanDeviceContext::Create(const VulkanDeviceOptions& options,
                                                                 std::string* unavailable_reason) {
  std::unique_ptr<VulkanDeviceContext> context = OpenInstance(options, unavailable_reason);
  if (context == nullptr) {
    return nullptr;
  }
  const std::vector<VulkanDeviceCandidate> candidates =
      VulkanDeviceCandidateEnumerator::Run(*context->handles_);
  const VulkanDeviceCandidate* candidate = SelectCandidate(candidates, options, unavailable_reason);
  if (candidate == nullptr) {
    return nullptr;
  }
  context->CreateLogicalDevice(*candidate, options);
  return context;
}

std::vector<VulkanDeviceDescription> VulkanDeviceContext::AvailableDevices(
    std::string* unavailable_reason) {
  const std::unique_ptr<VulkanDeviceContext> context =
      OpenInstance(VulkanDeviceOptions{}, unavailable_reason);
  std::vector<VulkanDeviceDescription> descriptions;
  if (context == nullptr) {
    return descriptions;
  }
  for (const auto& candidate : VulkanDeviceCandidateEnumerator::Run(*context->handles_)) {
    descriptions.push_back(candidate.description());
  }
  return descriptions;
}

VulkanDeviceContext::VulkanDeviceContext(std::unique_ptr<VulkanLibraryAccessor> library)
    : library_(std::move(library)), handles_(std::make_unique<VulkanDeviceHandles>()) {}

VulkanDeviceContext::~VulkanDeviceContext() {
  VulkanDeviceHandles& handles = *handles_;
  if (handles.device() != VK_NULL_HANDLE) {
    if (handles.functions().vkDeviceWaitIdle != nullptr) {
      static_cast<void>(handles.functions().vkDeviceWaitIdle(handles.device()));
    }
    handles.functions().vkDestroyDevice(handles.device(), nullptr);
  }
  if (handles.messenger() != VK_NULL_HANDLE) {
    handles.debug_utils_functions().vkDestroyDebugUtilsMessengerEXT(handles.instance(),
                                                                    handles.messenger(), nullptr);
  }
  if (handles.instance() != VK_NULL_HANDLE) {
    handles.instance_functions().vkDestroyInstance(handles.instance(), nullptr);
  }
}

bool VulkanDeviceContext::has_instance_extension(const std::string& name) const {
  return std::find(instance_extensions_.begin(), instance_extensions_.end(), name) !=
         instance_extensions_.end();
}

bool VulkanDeviceContext::has_device_extension(const std::string& name) const {
  return std::find(device_extensions_.begin(), device_extensions_.end(), name) !=
         device_extensions_.end();
}

int VulkanDeviceContext::validation_error_count() const {
  return validation_log_ == nullptr ? 0 : validation_log_->error_count();
}

std::vector<std::string> VulkanDeviceContext::validation_errors() const {
  return validation_log_ == nullptr ? std::vector<std::string>{} : validation_log_->errors();
}

std::nullptr_t VulkanDeviceContext::ReportUnavailable(std::string* unavailable_reason,
                                                      const std::string& reason) {
  if (unavailable_reason != nullptr) {
    *unavailable_reason = reason;
  }
  return nullptr;
}

std::unique_ptr<VulkanDeviceContext> VulkanDeviceContext::OpenInstance(
    const VulkanDeviceOptions& options, std::string* unavailable_reason) {
  const std::lock_guard<std::mutex> lock(instance_mutex_);
  std::unique_ptr<VulkanLibraryAccessor> library =
      VulkanLibraryAccessor::Open(options.runtime_library_names());
  if (library == nullptr) {
    return ReportUnavailable(unavailable_reason,
                             "No Vulkan runtime is installed (the Vulkan loader library could "
                             "not be loaded).");
  }
  std::unique_ptr<VulkanDeviceContext> context(new VulkanDeviceContext(std::move(library)));
  VulkanDeviceHandles& handles = *context->handles_;
  VulkanFunctionLoader::LoadGlobalFunctions(context->library_->get_instance_proc_address(),
                                            &handles.global_functions());
  const std::string loader_failure = FindLoaderFailure(handles.global_functions());
  if (!loader_failure.empty()) {
    return ReportUnavailable(unavailable_reason, loader_failure);
  }
  const PFN_vkGetInstanceProcAddrLUNARG driver =
      context->library_->driver_get_instance_proc_address();
  const VulkanInstanceExtensionSelection selection =
      SelectInstanceExtensions(handles, options, driver);
  if (driver != nullptr && !selection.loads_driver_directly()) {
    return ReportUnavailable(unavailable_reason,
                             "The Vulkan loader lacks VK_LUNARG_direct_driver_loading, which hands "
                             "it the bundled driver.");
  }
  context->instance_extensions_ = selection.enabled();
  if (selection.uses_validation()) {
    context->validation_log_ = options.validation_log() != nullptr
                                   ? options.validation_log()
                                   : std::make_shared<VulkanValidationLog>();
  }
  const VkResult instance_result =
      VulkanInstanceCreator::Run(selection, driver, options.uses_metal_argument_buffers(),
                                 context->validation_log_.get(), &handles);
  if (instance_result != VK_SUCCESS) {
    return ReportUnavailable(unavailable_reason,
                             "Creating a Vulkan 1.3 instance failed: " +
                                 VulkanResultNameConverter::Run(instance_result) + ".");
  }
  const std::string function_failure = LoadInstanceFunctions(&handles);
  if (!function_failure.empty()) {
    return ReportUnavailable(unavailable_reason, function_failure);
  }
  if (selection.uses_validation()) {
    VulkanInstanceCreator::CreateMessenger(context->validation_log_.get(), &handles);
  }
  return context;
}

std::string VulkanDeviceContext::FindLoaderFailure(const VulkanGlobalFunctions& functions) {
  if (functions.vkCreateInstance == nullptr ||
      functions.vkEnumerateInstanceLayerProperties == nullptr ||
      functions.vkEnumerateInstanceExtensionProperties == nullptr) {
    return "The Vulkan loader is incomplete.";
  }
  std::uint32_t loader_version = VK_API_VERSION_1_0;
  if (functions.vkEnumerateInstanceVersion != nullptr) {
    VulkanResultValidator::Run(functions.vkEnumerateInstanceVersion(&loader_version),
                               "vkEnumerateInstanceVersion");
  }
  if (loader_version < VK_API_VERSION_1_3) {
    return "The Vulkan loader supports Vulkan " +
           std::to_string(VK_API_VERSION_MAJOR(loader_version)) + "." +
           std::to_string(VK_API_VERSION_MINOR(loader_version)) + "; the renderer needs 1.3.";
  }
  return "";
}

VulkanInstanceExtensionSelection VulkanDeviceContext::SelectInstanceExtensions(
    const VulkanDeviceHandles& handles, const VulkanDeviceOptions& options,
    PFN_vkGetInstanceProcAddrLUNARG driver_get_instance_proc_address) {
  const std::vector<std::string> offered =
      VulkanExtensionEnumerator::InstanceExtensionNames(handles, nullptr);
  std::optional<std::vector<std::string>> driver_offered;
  if (driver_get_instance_proc_address != nullptr) {
    driver_offered =
        VulkanExtensionEnumerator::DriverInstanceExtensionNames(driver_get_instance_proc_address);
  }
  std::optional<std::vector<std::string>> validation_layer_offered;
  if (options.enable_validation() &&
      VulkanExtensionEnumerator::IsLayerAvailable(
          handles, VulkanInstanceLayerSettings::kValidationLayerName_)) {
    validation_layer_offered = VulkanExtensionEnumerator::InstanceExtensionNames(
        handles, VulkanInstanceLayerSettings::kValidationLayerName_);
  }
  return VulkanInstanceExtensionCalculator::Run(offered, options.optional_instance_extensions(),
                                                driver_offered, validation_layer_offered);
}

std::string VulkanDeviceContext::LoadInstanceFunctions(VulkanDeviceHandles* handles) {
  const char* missing_function = VulkanFunctionLoader::LoadInstanceFunctions(handles);
  if (missing_function == nullptr) {
    return "";
  }
  if (handles->instance_functions().vkDestroyInstance == nullptr) {
    handles->set_instance(VK_NULL_HANDLE);
  }
  return std::string("The Vulkan runtime lacks ") + missing_function + ".";
}

const VulkanDeviceCandidate* VulkanDeviceContext::SelectCandidate(
    const std::vector<VulkanDeviceCandidate>& candidates, const VulkanDeviceOptions& options,
    std::string* unavailable_reason) {
  std::vector<VulkanDeviceDescription> descriptions;
  for (const auto& candidate : candidates) {
    descriptions.push_back(candidate.description());
  }
  const VulkanDeviceSelection selection =
      VulkanDeviceSelectionCalculator::Run(descriptions, options);
  if (!selection.index().has_value()) {
    return ReportUnavailable(unavailable_reason, selection.unavailable_reason());
  }
  return &candidates[*selection.index()];
}

void VulkanDeviceContext::CreateLogicalDevice(const VulkanDeviceCandidate& candidate,
                                              const VulkanDeviceOptions& options) {
  const std::vector<std::string> extensions = VulkanDeviceBaselineChecker::EnabledExtensions(
      candidate.capabilities(), options.optional_device_extensions());
  VulkanLogicalDeviceCreator::Run(candidate, extensions, handles_.get());
  device_ = candidate.description();
  device_extensions_ = extensions;
}

const std::string& VulkanDeviceDescription::name() const {
  return name_;
}

void VulkanDeviceDescription::set_name(const std::string& name) {
  name_ = name;
}

VulkanDeviceType VulkanDeviceDescription::type() const {
  return type_;
}

void VulkanDeviceDescription::set_type(VulkanDeviceType type) {
  type_ = type;
}

std::uint32_t VulkanDeviceDescription::api_version() const {
  return api_version_;
}

void VulkanDeviceDescription::set_api_version(std::uint32_t api_version) {
  api_version_ = api_version;
}

std::uint32_t VulkanDeviceDescription::subgroup_size() const {
  return subgroup_size_;
}

void VulkanDeviceDescription::set_subgroup_size(std::uint32_t subgroup_size) {
  subgroup_size_ = subgroup_size;
}

const std::array<std::uint8_t, VK_UUID_SIZE>& VulkanDeviceDescription::device_uuid() const {
  return device_uuid_;
}

std::array<std::uint8_t, VK_UUID_SIZE>& VulkanDeviceDescription::device_uuid() {
  return device_uuid_;
}

void VulkanDeviceDescription::set_device_uuid(
    const std::array<std::uint8_t, VK_UUID_SIZE>& device_uuid) {
  device_uuid_ = device_uuid;
}

const std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& VulkanDeviceDescription::adapter_luid()
    const {
  return adapter_luid_;
}

std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& VulkanDeviceDescription::adapter_luid() {
  return adapter_luid_;
}

void VulkanDeviceDescription::set_adapter_luid(
    const std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& adapter_luid) {
  adapter_luid_ = adapter_luid;
}

const std::string& VulkanDeviceDescription::unsuitable_reason() const {
  return unsuitable_reason_;
}

void VulkanDeviceDescription::set_unsuitable_reason(const std::string& unsuitable_reason) {
  unsuitable_reason_ = unsuitable_reason;
}

const std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& VulkanDeviceOptions::adapter_luid()
    const {
  return adapter_luid_;
}

std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& VulkanDeviceOptions::adapter_luid() {
  return adapter_luid_;
}

void VulkanDeviceOptions::set_adapter_luid(
    const std::optional<std::array<std::uint8_t, VK_LUID_SIZE>>& adapter_luid) {
  adapter_luid_ = adapter_luid;
}

const std::optional<std::array<std::uint8_t, VK_UUID_SIZE>>& VulkanDeviceOptions::device_uuid()
    const {
  return device_uuid_;
}

std::optional<std::array<std::uint8_t, VK_UUID_SIZE>>& VulkanDeviceOptions::device_uuid() {
  return device_uuid_;
}

void VulkanDeviceOptions::set_device_uuid(
    const std::optional<std::array<std::uint8_t, VK_UUID_SIZE>>& device_uuid) {
  device_uuid_ = device_uuid;
}

bool VulkanDeviceOptions::enable_validation() const {
  return enable_validation_;
}

void VulkanDeviceOptions::set_enable_validation(bool enable_validation) {
  enable_validation_ = enable_validation;
}

const std::shared_ptr<VulkanValidationLog>& VulkanDeviceOptions::validation_log() const {
  return validation_log_;
}

void VulkanDeviceOptions::set_validation_log(std::shared_ptr<VulkanValidationLog> validation_log) {
  validation_log_ = std::move(validation_log);
}

const std::string& VulkanDeviceOptions::pipeline_cache_name() const {
  return pipeline_cache_name_;
}

void VulkanDeviceOptions::set_pipeline_cache_name(const std::string& pipeline_cache_name) {
  pipeline_cache_name_ = pipeline_cache_name;
}

bool VulkanDeviceOptions::uses_metal_argument_buffers() const {
  return uses_metal_argument_buffers_;
}

void VulkanDeviceOptions::set_uses_metal_argument_buffers(bool uses_metal_argument_buffers) {
  uses_metal_argument_buffers_ = uses_metal_argument_buffers;
}

const std::vector<std::string>& VulkanDeviceOptions::runtime_library_names() const {
  return runtime_library_names_;
}

std::vector<std::string>& VulkanDeviceOptions::runtime_library_names() {
  return runtime_library_names_;
}

void VulkanDeviceOptions::set_runtime_library_names(
    const std::vector<std::string>& runtime_library_names) {
  runtime_library_names_ = runtime_library_names;
}

const std::vector<std::string>& VulkanDeviceOptions::optional_instance_extensions() const {
  return optional_instance_extensions_;
}

std::vector<std::string>& VulkanDeviceOptions::optional_instance_extensions() {
  return optional_instance_extensions_;
}

void VulkanDeviceOptions::set_optional_instance_extensions(
    const std::vector<std::string>& optional_instance_extensions) {
  optional_instance_extensions_ = optional_instance_extensions;
}

const std::vector<std::string>& VulkanDeviceOptions::optional_device_extensions() const {
  return optional_device_extensions_;
}

std::vector<std::string>& VulkanDeviceOptions::optional_device_extensions() {
  return optional_device_extensions_;
}

void VulkanDeviceOptions::set_optional_device_extensions(
    const std::vector<std::string>& optional_device_extensions) {
  optional_device_extensions_ = optional_device_extensions;
}

const VulkanDeviceDescription& VulkanDeviceContext::device() const {
  return device_;
}

const std::string& VulkanDeviceContext::device_name() const {
  return device_.name();
}

const VulkanDeviceHandles& VulkanDeviceContext::handles() const {
  return *handles_;
}

bool VulkanDeviceContext::validation_enabled() const {
  return validation_log_ != nullptr;
}

}  // namespace phase::infrastructure::vulkan
