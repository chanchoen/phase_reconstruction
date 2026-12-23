#ifndef CORE_CACHE_VIEW_IMAGE_CACHE_H_
#define CORE_CACHE_VIEW_IMAGE_CACHE_H_

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "core/util/memory_budget/host_cache_budget_calculator.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/frame/view_image.h"
#include "domain/frame/view_image_source.h"

namespace phase::core::cache {

class ViewImageCache {
 public:
  static constexpr std::size_t kDefaultBudgetBytes_ =
      util::HostCacheBudgetCalculator::kViewImageWantedBytes_;

  explicit ViewImageCache(std::size_t budget_bytes = 0);
  ~ViewImageCache();
  ViewImageCache(const ViewImageCache&) = delete;
  ViewImageCache& operator=(const ViewImageCache&) = delete;

  std::shared_ptr<const domain::frame::RgbImage> Read(
      const std::shared_ptr<const domain::frame::ViewImageSource>& source);
  void Prefetch(std::shared_ptr<const domain::frame::ViewImageSource> source);

  std::shared_ptr<const domain::frame::ViewImageSource> Adopt(
      std::shared_ptr<const domain::frame::RgbImage> codes,
      domain::frame::ViewImageSource description);
  std::shared_ptr<const domain::frame::ViewImageSource> AdoptFile(
      const std::filesystem::path& path, domain::frame::ViewImageSource description);
  bool SaveImage(const domain::frame::ViewImageSource& source, const std::filesystem::path& path);
  std::uint64_t store_token() const;
  std::shared_ptr<const domain::frame::RgbImage> ReadStored(std::uint64_t stored_id);

  std::shared_ptr<const domain::frame::RgbImage> ReadCodes(const domain::frame::ViewImage& image);
  std::optional<domain::frame::RenderedImage> Target(const domain::frame::OptimizationView& view);
  void Prefetch(const domain::frame::OptimizationView& view);

  void set_budget_bytes(std::size_t budget_bytes);
  std::size_t budget_bytes() const;
  std::size_t resident_bytes();
  std::size_t entry_count();
  std::uint64_t read_count() const;
  std::filesystem::path spill_directory() const;
  void set_spill_directory(const std::filesystem::path& spill_directory);
  std::size_t spilled_count();

 private:
  struct Entry {
    std::shared_ptr<const domain::frame::RgbImage> codes;
    std::uint64_t last_use = 0;
  };

  struct Spill {
    std::uint64_t stored_id = 0;
    std::shared_ptr<const domain::frame::RgbImage> codes;
  };

  struct DroppedImages {
    std::mutex mutex;
    std::vector<std::uint64_t> stored_ids;
  };

  struct Hold {
    ~Hold();

    std::shared_ptr<DroppedImages> dropped;
    std::uint64_t stored_id = 0;
  };

  std::shared_ptr<const void> HoldOf(std::uint64_t stored_id) const;
  void ReleaseDroppedLocked();
  void ReleaseStoredLocked(std::uint64_t stored_id);

  std::shared_ptr<const domain::frame::RgbImage> FindLocked(std::uint64_t stored_id);
  std::shared_ptr<const domain::frame::RgbImage> LoadStoredLocked(
      std::unique_lock<std::mutex>* lock, const domain::frame::ViewImageSource& source);
  void InsertLocked(std::uint64_t stored_id, std::shared_ptr<const domain::frame::RgbImage> codes);
  void EvictLocked(std::uint64_t protected_id);
  bool QueueSpillLocked(std::uint64_t stored_id, const Entry& entry);
  void WriteSpill(std::unique_lock<std::mutex>* lock, Spill spill);
  std::filesystem::path SpillDirectoryLocked();
  void PrefetchLoop();
  void StartWorkerLocked();
  static domain::frame::RenderedImage ToTarget(const domain::frame::RgbImage& codes);

  static constexpr std::size_t kMaxQueuedPrefetches_ = 4;
  static constexpr int kSpillJpegQuality_ = 95;
  static constexpr std::uint64_t kNoStoredId_ = 0;

  mutable std::mutex mutex_;
  std::condition_variable changed_;
  std::size_t budget_bytes_ = kDefaultBudgetBytes_;
  std::map<std::uint64_t, Entry> entries_;
  std::size_t resident_bytes_ = 0;
  std::uint64_t use_counter_ = 0;
  std::uint64_t read_count_ = 0;
  std::set<std::uint64_t> in_flight_;
  std::uint64_t next_stored_id_ = 0;
  std::uint64_t store_token_ = 0;
  std::map<std::uint64_t, std::filesystem::path> spilled_;
  std::set<std::uint64_t> spilling_;
  std::set<std::uint64_t> dropped_while_spilling_;
  std::set<std::uint64_t> unspillable_;
  std::shared_ptr<DroppedImages> dropped_ = std::make_shared<DroppedImages>();
  std::deque<Spill> spill_queue_;
  std::filesystem::path spill_directory_;
  bool owns_spill_directory_ = false;
  std::deque<std::shared_ptr<const domain::frame::ViewImageSource>> queue_;
  bool is_stopping_ = false;
  std::thread worker_;
  static constexpr std::size_t kByteValueCount_ = 256;
};

}  // namespace phase::core::cache

#endif  // CORE_CACHE_VIEW_IMAGE_CACHE_H_
