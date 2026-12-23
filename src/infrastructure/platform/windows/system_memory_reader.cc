#include "infrastructure/platform/windows/system_memory_reader.h"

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

domain::capability::AvailableMemory SystemMemoryReader::Run() {
  domain::capability::AvailableMemory memory;
  memory.set_ram_bytes(ReadAvailableRam());
  memory.set_vram_bytes(ReadAvailableVram());
  return memory;
}

std::optional<std::uint64_t> SystemMemoryReader::ReadAvailableRam() {
  MEMORYSTATUSEX status{};
  status.dwLength = sizeof(status);
  if (GlobalMemoryStatusEx(&status) == 0) {
    return std::nullopt;
  }
  return static_cast<std::uint64_t>(status.ullAvailPhys);
}

std::optional<std::uint64_t> SystemMemoryReader::ReadAvailableVram() {
  Microsoft::WRL::ComPtr<IDXGIAdapter3> adapter;
  adapter.Attach(HighPerformanceAdapterFinder::OpenAdapter());
  if (adapter == nullptr) {
    return std::nullopt;
  }
  DXGI_QUERY_VIDEO_MEMORY_INFO memory{};
  if (FAILED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &memory))) {
    return std::nullopt;
  }
  return memory.Budget > memory.CurrentUsage ? memory.Budget - memory.CurrentUsage : 0;
}

}  // namespace phase::infrastructure::platform::windows
