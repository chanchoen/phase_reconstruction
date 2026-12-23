#include "core/util/memory_budget/host_cache_budget_calculator.h"

#include <algorithm>
#include <vector>

#include "core/util/memory_budget/memory_consumer_share_calculator.h"

namespace phase::core::util {

const std::optional<std::uint64_t>& HostCacheUsage::available_ram_bytes() const {
  return available_ram_bytes_;
}

void HostCacheUsage::set_available_ram_bytes(
    const std::optional<std::uint64_t>& available_ram_bytes) {
  available_ram_bytes_ = available_ram_bytes;
}

std::size_t HostCacheUsage::resident_bytes() const {
  return resident_bytes_;
}

void HostCacheUsage::set_resident_bytes(std::size_t resident_bytes) {
  resident_bytes_ = resident_bytes;
}

std::size_t HostCacheUsage::requested_graph_artifact_bytes() const {
  return requested_graph_artifact_bytes_;
}

void HostCacheUsage::set_requested_graph_artifact_bytes(
    std::size_t requested_graph_artifact_bytes) {
  requested_graph_artifact_bytes_ = requested_graph_artifact_bytes;
}

domain::capability::MemoryPressure HostCacheUsage::pressure() const {
  return pressure_;
}

void HostCacheUsage::set_pressure(domain::capability::MemoryPressure pressure) {
  pressure_ = pressure;
}

std::size_t HostCacheBudgets::view_image_bytes() const {
  return view_image_bytes_;
}

void HostCacheBudgets::set_view_image_bytes(std::size_t view_image_bytes) {
  view_image_bytes_ = view_image_bytes;
}

std::size_t HostCacheBudgets::graph_artifact_bytes() const {
  return graph_artifact_bytes_;
}

void HostCacheBudgets::set_graph_artifact_bytes(std::size_t graph_artifact_bytes) {
  graph_artifact_bytes_ = graph_artifact_bytes;
}

HostCacheBudgets HostCacheBudgetCalculator::Run(const HostCacheUsage& usage) {
  const std::size_t graph_wanted = CalculateGraphArtifactWantedBytes(usage);
  HostCacheBudgets budgets;
  if (!usage.available_ram_bytes().has_value()) {
    budgets.set_view_image_bytes(kViewImageWantedBytes_);
    budgets.set_graph_artifact_bytes(graph_wanted);
    return budgets;
  }
  MemoryConsumerDemand view_images;
  view_images.set_name("view_images");
  view_images.set_minimum_bytes(kViewImageMinimumBytes_);
  view_images.set_wanted_bytes(kViewImageWantedBytes_);
  view_images.set_priority(kViewImagePriority_);
  MemoryConsumerDemand graph_artifacts;
  graph_artifacts.set_name("graph_artifacts");
  graph_artifacts.set_minimum_bytes(kGraphArtifactMinimumBytes_);
  graph_artifacts.set_wanted_bytes(graph_wanted);
  graph_artifacts.set_priority(kGraphArtifactPriority_);
  const std::vector<MemoryConsumerShare> shares = MemoryConsumerShareCalculator::Run(
      CalculateHostBudgetBytes(usage), {view_images, graph_artifacts});
  budgets.set_view_image_bytes(std::max(shares[0].allowed_bytes(), kViewImageMinimumBytes_));
  budgets.set_graph_artifact_bytes(
      std::max(shares[1].allowed_bytes(), std::min(kGraphArtifactMinimumBytes_, graph_wanted)));
  return budgets;
}

bool HostCacheBudgetCalculator::HasChangedEnough(const HostCacheBudgets& applied,
                                                 const HostCacheBudgets& next) {
  return HasChangedEnough(applied.view_image_bytes(), next.view_image_bytes()) ||
         HasChangedEnough(applied.graph_artifact_bytes(), next.graph_artifact_bytes());
}

std::size_t HostCacheBudgetCalculator::CalculateGraphArtifactWantedBytes(
    const HostCacheUsage& usage) {
  return usage.requested_graph_artifact_bytes() > 0 ? usage.requested_graph_artifact_bytes()
                                                    : kGraphArtifactWantedBytes_;
}

std::size_t HostCacheBudgetCalculator::CalculateHostBudgetBytes(const HostCacheUsage& usage) {
  const double host_bytes = static_cast<double>(*usage.available_ram_bytes()) +
                            static_cast<double>(usage.resident_bytes());
  return static_cast<std::size_t>(host_bytes * kHostCacheShare_ *
                                  CalculatePressureShare(usage.pressure()));
}

double HostCacheBudgetCalculator::CalculatePressureShare(
    domain::capability::MemoryPressure pressure) {
  switch (pressure) {
    case domain::capability::MemoryPressure::kNormal:
      return 1.0;
    case domain::capability::MemoryPressure::kWarning:
      return kWarningShare_;
    case domain::capability::MemoryPressure::kCritical:
      return kCriticalShare_;
  }
  return 1.0;
}

bool HostCacheBudgetCalculator::HasChangedEnough(std::size_t applied, std::size_t next) {
  if (applied == 0) {
    return next != 0;
  }
  const double ratio = static_cast<double>(next) / static_cast<double>(applied);
  return ratio > kChangeRatio_ || ratio * kChangeRatio_ < 1.0;
}

}  // namespace phase::core::util
