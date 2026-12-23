#include "core/cache/view_image_cache.h"

#include <array>
#include <random>
#include <system_error>
#include <utility>

#include "core/io/image/image_reader.h"
#include "core/io/image/image_writer.h"

namespace phase::core::cache {

ViewImageCache::ViewImageCache(std::size_t budget_bytes)
    : budget_bytes_(budget_bytes == 0 ? kDefaultBudgetBytes_ : budget_bytes) {
  std::random_device device;
  store_token_ = (static_cast<std::uint64_t>(device()) << 32) | device();
}

ViewImageCache::~ViewImageCache() {
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    is_stopping_ = true;
  }
  changed_.notify_all();
  if (worker_.joinable()) {
    worker_.join();
  }
  if (owns_spill_directory_) {
    std::error_code error;
    std::filesystem::remove_all(spill_directory_, error);
  }
}

std::shared_ptr<const domain::frame::ViewImageSource> ViewImageCache::Adopt(
    std::shared_ptr<const domain::frame::RgbImage> codes,
    domain::frame::ViewImageSource description) {
  if (codes == nullptr || !codes->IsValid()) {
    return nullptr;
  }
  std::shared_ptr<domain::frame::ViewImageSource> source =
      std::make_shared<domain::frame::ViewImageSource>(std::move(description));
  source->set_kind(domain::frame::ViewImageSourceKind::kStoredImage);
  source->set_path(std::filesystem::path());
  source->set_width(codes->width());
  source->set_height(codes->height());
  if (source->decoded_width() <= 0 || source->decoded_height() <= 0) {
    source->set_decoded_width(codes->width());
    source->set_decoded_height(codes->height());
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  ReleaseDroppedLocked();
  source->set_stored_id(++next_stored_id_);
  source->set_hold(HoldOf(source->stored_id()));
  InsertLocked(source->stored_id(), std::move(codes));
  EvictLocked(source->stored_id());
  return source;
}

std::shared_ptr<const domain::frame::ViewImageSource> ViewImageCache::AdoptFile(
    const std::filesystem::path& path, domain::frame::ViewImageSource description) {
  if (description.width() <= 0 || description.height() <= 0) {
    return nullptr;
  }
  std::shared_ptr<domain::frame::ViewImageSource> source =
      std::make_shared<domain::frame::ViewImageSource>(std::move(description));
  source->set_kind(domain::frame::ViewImageSourceKind::kStoredImage);
  source->set_path(std::filesystem::path());
  std::filesystem::path held;
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    ReleaseDroppedLocked();
    const std::filesystem::path directory = SpillDirectoryLocked();
    if (directory.empty()) {
      return nullptr;
    }
    source->set_stored_id(++next_stored_id_);
    held = directory / (std::to_string(source->stored_id()) + ".jpg");
  }
  std::error_code error;
  std::filesystem::copy_file(path, held, std::filesystem::copy_options::overwrite_existing, error);
  if (error) {
    return nullptr;
  }
  const std::lock_guard<std::mutex> lock(mutex_);
  spilled_[source->stored_id()] = held;
  source->set_hold(HoldOf(source->stored_id()));
  return source;
}

std::uint64_t ViewImageCache::store_token() const {
  return store_token_;
}

std::shared_ptr<const domain::frame::RgbImage> ViewImageCache::ReadStored(std::uint64_t stored_id) {
  std::unique_lock<std::mutex> lock(mutex_);
  ReleaseDroppedLocked();
  if (std::shared_ptr<const domain::frame::RgbImage> codes = FindLocked(stored_id)) {
    return codes;
  }
  const std::map<std::uint64_t, std::filesystem::path>::const_iterator spilled =
      spilled_.find(stored_id);
  if (spilled == spilled_.end()) {
    return nullptr;
  }
  const std::filesystem::path path = spilled->second;
  lock.unlock();
  return io::ImageReader::Run(path);
}

bool ViewImageCache::SaveImage(const domain::frame::ViewImageSource& source,
                               const std::filesystem::path& path) {
  std::error_code error;
  if (path.has_parent_path()) {
    std::filesystem::create_directories(path.parent_path(), error);
  }
  std::optional<std::filesystem::path> spilled;
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    const std::map<std::uint64_t, std::filesystem::path>::const_iterator found =
        spilled_.find(source.stored_id());
    if (found != spilled_.end()) {
      spilled = found->second;
    }
  }
  if (spilled.has_value()) {
    error.clear();
    std::filesystem::copy_file(*spilled, path, std::filesystem::copy_options::overwrite_existing,
                               error);
    return !error;
  }
  const std::shared_ptr<const domain::frame::RgbImage> codes =
      Read(std::make_shared<const domain::frame::ViewImageSource>(source));
  return codes != nullptr && io::ImageWriter::Run(*codes, path, kSpillJpegQuality_);
}

std::shared_ptr<const domain::frame::RgbImage> ViewImageCache::Read(
    const std::shared_ptr<const domain::frame::ViewImageSource>& source) {
  if (source == nullptr || source->kind() != domain::frame::ViewImageSourceKind::kStoredImage) {
    return nullptr;
  }
  std::unique_lock<std::mutex> lock(mutex_);
  ReleaseDroppedLocked();
  while (true) {
    if (std::shared_ptr<const domain::frame::RgbImage> codes = FindLocked(source->stored_id())) {
      return codes;
    }
    if (in_flight_.count(source->stored_id()) == 0) {
      break;
    }
    changed_.wait(lock);
  }
  return LoadStoredLocked(&lock, *source);
}

void ViewImageCache::Prefetch(std::shared_ptr<const domain::frame::ViewImageSource> source) {
  if (source == nullptr || source->kind() != domain::frame::ViewImageSourceKind::kStoredImage) {
    return;
  }
  {
    const std::lock_guard<std::mutex> lock(mutex_);
    if (entries_.count(source->stored_id()) > 0 || in_flight_.count(source->stored_id()) > 0 ||
        queue_.size() >= kMaxQueuedPrefetches_) {
      return;
    }
    queue_.push_back(std::move(source));
    StartWorkerLocked();
  }
  changed_.notify_all();
}

std::shared_ptr<const domain::frame::RgbImage> ViewImageCache::ReadCodes(
    const domain::frame::ViewImage& image) {
  if (image.codes() != nullptr) {
    return image.codes();
  }
  return Read(image.source());
}

std::optional<domain::frame::RenderedImage> ViewImageCache::Target(
    const domain::frame::OptimizationView& view) {
  if (view.image().width() == 0 || view.image().height() == 0) {
    return domain::frame::RenderedImage();
  }
  const std::shared_ptr<const domain::frame::RgbImage> codes = ReadCodes(view.image());
  if (codes == nullptr) {
    return std::nullopt;
  }
  return ToTarget(*codes);
}

void ViewImageCache::Prefetch(const domain::frame::OptimizationView& view) {
  if (view.image().codes() == nullptr) {
    Prefetch(view.image().source());
  }
}

void ViewImageCache::set_budget_bytes(std::size_t budget_bytes) {
  const std::lock_guard<std::mutex> lock(mutex_);
  budget_bytes_ = budget_bytes == 0 ? kDefaultBudgetBytes_ : budget_bytes;
  ReleaseDroppedLocked();
  EvictLocked(kNoStoredId_);
}

std::size_t ViewImageCache::budget_bytes() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return budget_bytes_;
}

std::size_t ViewImageCache::resident_bytes() {
  const std::lock_guard<std::mutex> lock(mutex_);
  ReleaseDroppedLocked();
  return resident_bytes_;
}

std::size_t ViewImageCache::entry_count() {
  const std::lock_guard<std::mutex> lock(mutex_);
  ReleaseDroppedLocked();
  return entries_.size();
}

std::uint64_t ViewImageCache::read_count() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return read_count_;
}

std::filesystem::path ViewImageCache::spill_directory() const {
  const std::lock_guard<std::mutex> lock(mutex_);
  return spill_directory_;
}

void ViewImageCache::set_spill_directory(const std::filesystem::path& spill_directory) {
  const std::lock_guard<std::mutex> lock(mutex_);
  spill_directory_ = spill_directory;
  owns_spill_directory_ = false;
}

std::size_t ViewImageCache::spilled_count() {
  const std::lock_guard<std::mutex> lock(mutex_);
  ReleaseDroppedLocked();
  return spilled_.size();
}

ViewImageCache::Hold::~Hold() {
  const std::lock_guard<std::mutex> lock(dropped->mutex);
  dropped->stored_ids.push_back(stored_id);
}

std::shared_ptr<const void> ViewImageCache::HoldOf(std::uint64_t stored_id) const {
  std::shared_ptr<Hold> hold = std::make_shared<Hold>();
  hold->dropped = dropped_;
  hold->stored_id = stored_id;
  return hold;
}

void ViewImageCache::ReleaseDroppedLocked() {
  std::vector<std::uint64_t> stored_ids;
  {
    const std::lock_guard<std::mutex> lock(dropped_->mutex);
    stored_ids.swap(dropped_->stored_ids);
  }
  for (const std::uint64_t stored_id : stored_ids) {
    ReleaseStoredLocked(stored_id);
  }
}

void ViewImageCache::ReleaseStoredLocked(std::uint64_t stored_id) {
  const std::map<std::uint64_t, Entry>::iterator entry = entries_.find(stored_id);
  if (entry != entries_.end()) {
    resident_bytes_ -= entry->second.codes->pixels().size();
    entries_.erase(entry);
  }
  const std::map<std::uint64_t, std::filesystem::path>::iterator spilled = spilled_.find(stored_id);
  if (spilled != spilled_.end()) {
    std::error_code error;
    std::filesystem::remove(spilled->second, error);
    spilled_.erase(spilled);
  }
  unspillable_.erase(stored_id);
  if (spilling_.count(stored_id) > 0) {
    dropped_while_spilling_.insert(stored_id);
  }
}

std::shared_ptr<const domain::frame::RgbImage> ViewImageCache::FindLocked(std::uint64_t stored_id) {
  const std::map<std::uint64_t, Entry>::iterator found = entries_.find(stored_id);
  if (found == entries_.end()) {
    return nullptr;
  }
  found->second.last_use = ++use_counter_;
  return found->second.codes;
}

std::shared_ptr<const domain::frame::RgbImage> ViewImageCache::LoadStoredLocked(
    std::unique_lock<std::mutex>* lock, const domain::frame::ViewImageSource& source) {
  const std::uint64_t stored_id = source.stored_id();
  const std::map<std::uint64_t, std::filesystem::path>::const_iterator found =
      spilled_.find(stored_id);
  if (found == spilled_.end()) {
    return nullptr;
  }
  const std::filesystem::path path = found->second;
  in_flight_.insert(stored_id);
  ++read_count_;
  lock->unlock();
  std::shared_ptr<const domain::frame::RgbImage> codes = io::ImageReader::Run(path);
  if (codes != nullptr &&
      (codes->width() != source.width() || codes->height() != source.height())) {
    codes = nullptr;
  }
  lock->lock();
  in_flight_.erase(stored_id);
  if (codes != nullptr) {
    InsertLocked(stored_id, codes);
    EvictLocked(stored_id);
  }
  changed_.notify_all();
  return codes;
}

void ViewImageCache::InsertLocked(std::uint64_t stored_id,
                                  std::shared_ptr<const domain::frame::RgbImage> codes) {
  const std::map<std::uint64_t, Entry>::iterator found = entries_.find(stored_id);
  if (found != entries_.end()) {
    resident_bytes_ -= found->second.codes->pixels().size();
    entries_.erase(found);
  }
  resident_bytes_ += codes->pixels().size();
  Entry entry;
  entry.codes = std::move(codes);
  entry.last_use = ++use_counter_;
  entries_.emplace(stored_id, std::move(entry));
}

void ViewImageCache::EvictLocked(std::uint64_t protected_id) {
  while (resident_bytes_ > budget_bytes_) {
    std::map<std::uint64_t, Entry>::iterator oldest = entries_.end();
    for (std::map<std::uint64_t, Entry>::iterator entry = entries_.begin(); entry != entries_.end();
         ++entry) {
      if (entry->first == protected_id || spilling_.count(entry->first) > 0 ||
          unspillable_.count(entry->first) > 0) {
        continue;
      }
      if (oldest == entries_.end() || entry->second.last_use < oldest->second.last_use) {
        oldest = entry;
      }
    }
    if (oldest == entries_.end()) {
      return;
    }
    if (QueueSpillLocked(oldest->first, oldest->second)) {
      continue;
    }
    resident_bytes_ -= oldest->second.codes->pixels().size();
    entries_.erase(oldest);
  }
}

bool ViewImageCache::QueueSpillLocked(std::uint64_t stored_id, const Entry& entry) {
  if (spilled_.count(stored_id) > 0) {
    return false;
  }
  spilling_.insert(stored_id);
  Spill spill;
  spill.stored_id = stored_id;
  spill.codes = entry.codes;
  spill_queue_.push_back(std::move(spill));
  StartWorkerLocked();
  changed_.notify_all();
  return true;
}

void ViewImageCache::WriteSpill(std::unique_lock<std::mutex>* lock, Spill spill) {
  const std::filesystem::path directory = SpillDirectoryLocked();
  const std::filesystem::path path = directory / (std::to_string(spill.stored_id) + ".jpg");
  lock->unlock();
  const bool is_written =
      !directory.empty() && io::ImageWriter::Run(*spill.codes, path, kSpillJpegQuality_);
  lock->lock();
  spilling_.erase(spill.stored_id);
  const bool is_dropped = dropped_while_spilling_.erase(spill.stored_id) > 0;
  if (is_written && !is_dropped) {
    spilled_[spill.stored_id] = path;
  } else if (!directory.empty()) {
    std::error_code error;
    std::filesystem::remove(path, error);
  }
  if (!is_written && !is_dropped) {
    unspillable_.insert(spill.stored_id);
  }
  EvictLocked(kNoStoredId_);
  changed_.notify_all();
}

std::filesystem::path ViewImageCache::SpillDirectoryLocked() {
  std::error_code error;
  if (spill_directory_.empty()) {
    const std::filesystem::path temporary = std::filesystem::temp_directory_path(error);
    if (error || temporary.empty()) {
      return {};
    }
    std::random_device device;
    spill_directory_ = temporary / ("phase_image_spill_" + std::to_string(device()) + "_" +
                                    std::to_string(device()));
    owns_spill_directory_ = true;
  }
  std::filesystem::create_directories(spill_directory_, error);
  if (owns_spill_directory_) {
    std::filesystem::permissions(spill_directory_, std::filesystem::perms::owner_all, error);
  }
  return spill_directory_;
}

void ViewImageCache::StartWorkerLocked() {
  if (!worker_.joinable()) {
    worker_ = std::thread(&ViewImageCache::PrefetchLoop, this);
  }
}

void ViewImageCache::PrefetchLoop() {
  std::unique_lock<std::mutex> lock(mutex_);
  while (!is_stopping_) {
    if (!spill_queue_.empty()) {
      Spill spill = std::move(spill_queue_.front());
      spill_queue_.pop_front();
      WriteSpill(&lock, std::move(spill));
      continue;
    }
    if (queue_.empty()) {
      changed_.wait(lock);
      continue;
    }
    const std::shared_ptr<const domain::frame::ViewImageSource> source = std::move(queue_.front());
    queue_.pop_front();
    if (entries_.count(source->stored_id()) > 0 || in_flight_.count(source->stored_id()) > 0) {
      continue;
    }
    LoadStoredLocked(&lock, *source);
  }
}

domain::frame::RenderedImage ViewImageCache::ToTarget(const domain::frame::RgbImage& codes) {
  std::array<float, kByteValueCount_> values{};
  for (std::size_t code = 0; code < values.size(); ++code) {
    values[code] = static_cast<float>(code) / domain::frame::RgbImage::kMaxCodeValue_;
  }
  const int width = codes.width();
  const int height = codes.height();
  domain::frame::RenderedImage converted;
  Eigen::MatrixXf& red = converted.red();
  Eigen::MatrixXf& green = converted.green();
  Eigen::MatrixXf& blue = converted.blue();
  red.resize(height, width);
  green.resize(height, width);
  blue.resize(height, width);
  const std::uint8_t* pixel = codes.pixels().data();
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      red(y, x) = values[pixel[0]];
      green(y, x) = values[pixel[1]];
      blue(y, x) = values[pixel[2]];
      pixel += domain::frame::RgbImage::kChannelCount_;
    }
  }
  return converted;
}

}  // namespace phase::core::cache
