#include "infrastructure/platform/windows/high_performance_adapter_finder.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <dxgi1_6.h>
#include <windows.h>
#include <wrl/client.h>

#pragma comment(lib, "dxgi.lib")

namespace phase::infrastructure::platform::windows {

GpuAdapter HighPerformanceAdapterFinder::Run() {
  Microsoft::WRL::ComPtr<IDXGIFactory6> factory;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
    return {};
  }
  Microsoft::WRL::ComPtr<IDXGIAdapter1> preferred;
  if (FAILED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                 IID_PPV_ARGS(&preferred)))) {
    return {};
  }
  DXGI_ADAPTER_DESC1 preferred_description{};
  preferred->GetDesc1(&preferred_description);

  Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
  for (UINT index = 0; factory->EnumAdapters1(index, &adapter) != DXGI_ERROR_NOT_FOUND; ++index) {
    DXGI_ADAPTER_DESC1 description{};
    adapter->GetDesc1(&description);
    if (IsSameAdapter(description, preferred_description)) {
      return Adapter(static_cast<int>(index), ToUtf8(description.Description));
    }
  }
  return Adapter(0, ToUtf8(preferred_description.Description));
}

IDXGIAdapter3* HighPerformanceAdapterFinder::OpenAdapter() {
  Microsoft::WRL::ComPtr<IDXGIFactory6> factory;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
    return nullptr;
  }
  Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
  if (FAILED(factory->EnumAdapters1(static_cast<UINT>(Run().enumeration_index()), &adapter))) {
    return nullptr;
  }
  DXGI_ADAPTER_DESC1 description{};
  if (FAILED(adapter->GetDesc1(&description)) ||
      (description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0) {
    return nullptr;
  }
  Microsoft::WRL::ComPtr<IDXGIAdapter3> adapter3;
  if (FAILED(adapter.As(&adapter3))) {
    return nullptr;
  }
  return adapter3.Detach();
}

std::string HighPerformanceAdapterFinder::ToUtf8(const wchar_t* text) {
  const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
  if (size <= 1) {
    return {};
  }
  std::string utf8(static_cast<std::size_t>(size - 1), '\0');
  WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8.data(), size, nullptr, nullptr);
  return utf8;
}

bool HighPerformanceAdapterFinder::IsSameAdapter(const DXGI_ADAPTER_DESC1& lhs,
                                                 const DXGI_ADAPTER_DESC1& rhs) {
  return lhs.AdapterLuid.LowPart == rhs.AdapterLuid.LowPart &&
         lhs.AdapterLuid.HighPart == rhs.AdapterLuid.HighPart;
}

int GpuAdapter::enumeration_index() const {
  return enumeration_index_;
}

void GpuAdapter::set_enumeration_index(int enumeration_index) {
  enumeration_index_ = enumeration_index;
}

const std::string& GpuAdapter::description() const {
  return description_;
}

void GpuAdapter::set_description(const std::string& description) {
  description_ = description;
}

GpuAdapter HighPerformanceAdapterFinder::Adapter(int enumeration_index,
                                                 const std::string& description) {
  GpuAdapter adapter;
  adapter.set_enumeration_index(enumeration_index);
  adapter.set_description(description);
  return adapter;
}

}  // namespace phase::infrastructure::platform::windows
