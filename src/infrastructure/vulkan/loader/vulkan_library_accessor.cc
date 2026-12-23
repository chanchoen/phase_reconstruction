#include "infrastructure/vulkan/loader/vulkan_library_accessor.h"

#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <utility>

#include "core/io/path/text_path_converter.h"

namespace phase::infrastructure::vulkan {

std::unique_ptr<VulkanLibraryAccessor> VulkanLibraryAccessor::Open(
    const std::vector<std::string>& library_names) {
  const std::vector<std::string> names =
      library_names.empty() ? DefaultLibraryNames() : library_names;
  for (const auto& name : names) {
    std::unique_ptr<platform::current::SharedLibrary> library;
    void* symbol = OpenSymbol(name, kLoaderEntryName_, &library);
    if (symbol == nullptr) {
      continue;
    }
    std::unique_ptr<VulkanLibraryAccessor> accessor(new VulkanLibraryAccessor(
        std::move(library), ConvertSymbol<PFN_vkGetInstanceProcAddr>(symbol), name));
    const std::optional<std::string> driver_name = DriverLibraryName();
    if (driver_name.has_value() && !accessor->OpenDriver(*driver_name)) {
      return nullptr;
    }
    return accessor;
  }
  return nullptr;
}

VulkanLibraryAccessor::VulkanLibraryAccessor(
    std::unique_ptr<platform::current::SharedLibrary> library,
    PFN_vkGetInstanceProcAddr get_instance_proc_address, std::string library_name)
    : library_(std::move(library)),
      get_instance_proc_address_(get_instance_proc_address),
      library_name_(std::move(library_name)) {}

VulkanLibraryAccessor::~VulkanLibraryAccessor() = default;

void* VulkanLibraryAccessor::OpenSymbol(
    const std::string& name, const char* symbol_name,
    std::unique_ptr<platform::current::SharedLibrary>* library) {
  try {
    const std::filesystem::path path = core::io::TextPathConverter::Run(name);
    *library = path.has_parent_path() ? platform::current::SharedLibrary::Open(path, nullptr)
                                      : platform::current::SharedLibrary::OpenSystem(name, nullptr);
  } catch (const std::invalid_argument&) {
    return nullptr;
  }
  return *library == nullptr ? nullptr : (*library)->Symbol(symbol_name);
}

bool VulkanLibraryAccessor::OpenDriver(const std::string& name) {
  void* symbol = OpenSymbol(name, kDriverEntryName_, &driver_library_);
  if (symbol == nullptr) {
    return false;
  }
  driver_get_instance_proc_address_ = ConvertSymbol<PFN_vkGetInstanceProcAddrLUNARG>(symbol);
  return true;
}

template <typename Function>
Function VulkanLibraryAccessor::ConvertSymbol(void* symbol) {
  Function function = nullptr;
  static_assert(sizeof(function) == sizeof(symbol),
                "Function and object pointers must have the same size.");
  std::memcpy(&function, &symbol, sizeof(symbol));
  return function;
}

PFN_vkGetInstanceProcAddr VulkanLibraryAccessor::get_instance_proc_address() const {
  return get_instance_proc_address_;
}

PFN_vkGetInstanceProcAddrLUNARG VulkanLibraryAccessor::driver_get_instance_proc_address() const {
  return driver_get_instance_proc_address_;
}

const std::string& VulkanLibraryAccessor::library_name() const {
  return library_name_;
}

}  // namespace phase::infrastructure::vulkan
