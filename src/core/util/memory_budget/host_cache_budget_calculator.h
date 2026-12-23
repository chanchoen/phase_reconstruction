#ifndef CORE_UTIL_MEMORY_BUDGET_HOST_CACHE_BUDGET_CALCULATOR_H_
#define CORE_UTIL_MEMORY_BUDGET_HOST_CACHE_BUDGET_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <optional>

#include "domain/capability/memory_pressure.h"

namespace phase::core::util {

class HostCacheUsage {
 public:
  const std::optional<std::uint64_t>& available_ram_bytes() const;
  void set_available_ram_bytes(const std::optional<std::uint64_t>& available_ram_bytes);
  std::size_t resident_bytes() const;
  void set_resident_bytes(std::size_t resident_bytes);
  std::size_t requested_graph_artifact_bytes() const;
  void set_requested_graph_artifact_bytes(std::size_t requested_graph_artifact_bytes);
  domain::capability::MemoryPressure pressure() const;
  void set_pressure(domain::capability::MemoryPressure pressure);

 private:
  std::optional<std::uint64_t> available_ram_bytes_;
  std::size_t resident_bytes_ = 0;
  std::size_t requested_graph_artifact_bytes_ = 0;
  domain::capability::MemoryPressure pressure_ = domain::capability::MemoryPressure::kNormal;
};

class HostCacheBudgets {
 public:
  std::size_t view_image_bytes() const;
  void set_view_image_bytes(std::size_t view_image_bytes);
  std::size_t graph_artifact_bytes() const;
  void set_graph_artifact_bytes(std::size_t graph_artifact_bytes);

 private:
  std::size_t view_image_bytes_ = 0;
  std::size_t graph_artifact_bytes_ = 0;
};

class HostCacheBudgetCalculator {
 public:
  static HostCacheBudgets Run(const HostCacheUsage& usage);
  static bool HasChangedEnough(const HostCacheBudgets& applied, const HostCacheBudgets& next);

  static constexpr std::size_t kViewImageWantedBytes_ = std::size_t{2} << 30;
  static constexpr std::size_t kViewImageMinimumBytes_ = std::size_t{256} << 20;
  static constexpr std::size_t kGraphArtifactWantedBytes_ = std::size_t{4} << 30;
  static constexpr std::size_t kGraphArtifactMinimumBytes_ = std::size_t{512} << 20;
  static constexpr double kHostCacheShare_ = 0.5;
  static constexpr double kWarningShare_ = 0.5;
  static constexpr double kCriticalShare_ = 0.25;
  static constexpr double kChangeRatio_ = 1.25;

 private:
  static constexpr int kViewImagePriority_ = 1;
  static constexpr int kGraphArtifactPriority_ = 0;

  static std::size_t CalculateGraphArtifactWantedBytes(const HostCacheUsage& usage);
  static std::size_t CalculateHostBudgetBytes(const HostCacheUsage& usage);
  static double CalculatePressureShare(domain::capability::MemoryPressure pressure);
  static bool HasChangedEnough(std::size_t applied, std::size_t next);
};

}  // namespace phase::core::util

#endif  // CORE_UTIL_MEMORY_BUDGET_HOST_CACHE_BUDGET_CALCULATOR_H_
