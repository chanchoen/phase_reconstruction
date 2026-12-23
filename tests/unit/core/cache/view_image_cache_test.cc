#include "core/cache/view_image_cache.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "core/io/image/image_reader.h"
#include "core/io/image/image_writer.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/view_image.h"
#include "domain/frame/view_image_source.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::cache {

using ::phase::test_support::ScopedTempDirectory;

static domain::frame::RgbImage MakeCodes(int width, int height, int seed) {
  domain::frame::RgbImage image;
  image.set_width(width);
  image.set_height(height);
  std::vector<std::uint8_t>& pixels = image.pixels();
  pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
  for (std::size_t index = 0; index < pixels.size(); ++index) {
    pixels[index] = static_cast<std::uint8_t>((index * 7 + seed * 31) % 256);
  }
  return image;
}

static std::shared_ptr<const domain::frame::ViewImageSource> AdoptSaved(
    ViewImageCache& cache, const std::filesystem::path& path,
    const domain::frame::RgbImage& codes) {
  EXPECT_TRUE(io::ImageWriter::Run(codes, path));
  domain::frame::ViewImageSource description;
  description.set_width(codes.width());
  description.set_height(codes.height());
  return cache.AdoptFile(path, description);
}

TEST(ViewImageCache, KeepsTheMostRecentImagesInMemoryWithinTheBudget) {
  const ScopedTempDirectory directory;
  const std::size_t one = 16 * 8 * 3;
  ViewImageCache cache(2 * one);
  EXPECT_EQ(cache.budget_bytes(), 2 * one);
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> sources;
  std::vector<std::shared_ptr<const domain::frame::RgbImage>> codes;
  for (int index = 0; index < 4; ++index) {
    const std::filesystem::path path = directory.path() / ("v" + std::to_string(index) + ".png");
    sources.push_back(AdoptSaved(cache, path, MakeCodes(16, 8, index)));
    codes.push_back(io::ImageReader::Run(path));
  }
  for (int round = 0; round < 3; ++round) {
    for (std::size_t index = 0; index < sources.size(); ++index) {
      EXPECT_EQ(cache.Read(sources[index])->pixels(), codes[index]->pixels());
      EXPECT_LE(cache.resident_bytes(), 2 * one);
    }
  }
  EXPECT_EQ(cache.entry_count(), 2u);
  EXPECT_EQ(cache.read_count(), 12u);
  static_cast<void>(cache.Read(sources[3]));
  EXPECT_EQ(cache.read_count(), 12u);
  cache.set_budget_bytes(one);
  EXPECT_EQ(cache.entry_count(), 1u);
  EXPECT_EQ(ViewImageCache(0).budget_bytes(), ViewImageCache::kDefaultBudgetBytes_);
}

TEST(ViewImageCache, PrefetchBringsASpilledImageBackInTheBackground) {
  const ScopedTempDirectory directory;
  ViewImageCache cache(1 << 20);
  const std::filesystem::path path = directory.path() / "v.png";
  const std::shared_ptr<const domain::frame::ViewImageSource> source =
      AdoptSaved(cache, path, MakeCodes(32, 24, 3));
  EXPECT_EQ(cache.entry_count(), 0u) << "an adopted file stays on the disk until it is read";
  cache.Prefetch(source);
  for (int attempt = 0; attempt < 500 && cache.entry_count() == 0; ++attempt) {
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  EXPECT_EQ(cache.entry_count(), 1u);
  EXPECT_EQ(cache.Read(source)->pixels(), io::ImageReader::Run(path)->pixels());
  EXPECT_EQ(cache.read_count(), 1u);
}

TEST(ViewImageCache, ASourceThatNamesNoStoredImageIsNotRead) {
  const ScopedTempDirectory directory;
  const std::filesystem::path path = directory.path() / "saved.png";
  ASSERT_TRUE(io::ImageWriter::Run(MakeCodes(4, 4, 1), path));
  std::shared_ptr<domain::frame::ViewImageSource> saved =
      std::make_shared<domain::frame::ViewImageSource>();
  saved->set_kind(domain::frame::ViewImageSourceKind::kSavedFile);
  saved->set_path(path);
  saved->set_width(4);
  saved->set_height(4);
  ViewImageCache cache;
  EXPECT_EQ(cache.Read(saved), nullptr) << "a file is read only when the store adopts it";
  cache.Prefetch(saved);
  EXPECT_EQ(cache.read_count(), 0u);
  domain::frame::ViewImage image;
  image.set_width(4);
  image.set_height(4);
  image.set_source(saved);
  EXPECT_EQ(cache.ReadCodes(image), nullptr);
  domain::frame::OptimizationView view;
  view.set_image(image);
  EXPECT_FALSE(cache.Target(view).has_value());
  std::shared_ptr<domain::frame::ViewImageSource> unknown =
      std::make_shared<domain::frame::ViewImageSource>();
  unknown->set_stored_id(99);
  EXPECT_EQ(cache.Read(unknown), nullptr);
}

TEST(ViewImageCache, ConvertsCompactCodesToTheFloatTargetAtUse) {
  std::shared_ptr<domain::frame::RgbImage> codes =
      std::make_shared<domain::frame::RgbImage>(MakeCodes(5, 3, 2));
  ViewImageCache cache;
  domain::frame::OptimizationView view;
  view.image().set_width(codes->width());
  view.image().set_height(codes->height());
  view.image().set_codes(codes);
  const domain::frame::RenderedImage target = *cache.Target(view);
  ASSERT_EQ(target.red().rows(), 3);
  ASSERT_EQ(target.red().cols(), 5);
  EXPECT_EQ(target.alpha().size(), 0);
  EXPECT_EQ(target.green()(2, 4),
            static_cast<float>(codes->pixels()[(2 * 5 + 4) * 3 + 1]) / 255.0f);
  EXPECT_EQ(cache.read_count(), 0u);
}

TEST(ViewImageCache, ASourceOnlyViewReadsItsTargetThroughTheCache) {
  const ScopedTempDirectory directory;
  ViewImageCache cache(1 << 20);
  const std::shared_ptr<const domain::frame::ViewImageSource> source =
      AdoptSaved(cache, directory.path() / "v.png", MakeCodes(6, 4, 5));
  const domain::frame::RgbImage codes = *io::ImageReader::Run(directory.path() / "v.png");
  domain::frame::OptimizationView view;
  view.camera().set_width(6);
  view.camera().set_height(4);
  view.camera().set_fx(5.0f);
  view.camera().set_fy(5.0f);
  view.image().set_width(6);
  view.image().set_height(4);
  view.image().set_source(source);
  EXPECT_TRUE(view.IsValid());
  const domain::frame::RenderedImage target = *cache.Target(view);
  EXPECT_EQ(target.red()(1, 2), static_cast<float>(codes.pixels()[(1 * 6 + 2) * 3]) / 255.0f);
  EXPECT_EQ(cache.read_count(), 1u);
  EXPECT_EQ(cache.entry_count(), 1u);
  static_cast<void>(cache.Target(view));
  EXPECT_EQ(cache.read_count(), 1u);
}

static domain::frame::ViewImageSource OrientedAs(int orientation) {
  domain::frame::ViewImageSource description;
  description.set_orientation(orientation);
  return description;
}

static bool WaitForSpillsWithin(ViewImageCache& cache, std::size_t count,
                                std::chrono::milliseconds timeout) {
  const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;
  while (cache.spilled_count() < count) {
    if (std::chrono::steady_clock::now() > deadline) {
      return false;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  return true;
}

static bool WaitForSpills(ViewImageCache& cache, std::size_t count) {
  return WaitForSpillsWithin(cache, count, std::chrono::seconds(10));
}

TEST(ViewImageCache, AnAdoptedImageStaysInMemoryWithinTheBudget) {
  ViewImageCache cache(1 << 20);
  const std::shared_ptr<const domain::frame::RgbImage> codes =
      std::make_shared<const domain::frame::RgbImage>(MakeCodes(16, 8, 1));
  const std::shared_ptr<const domain::frame::ViewImageSource> source =
      cache.Adopt(codes, OrientedAs(6));
  ASSERT_NE(source, nullptr);
  EXPECT_EQ(source->kind(), domain::frame::ViewImageSourceKind::kStoredImage);
  EXPECT_EQ(source->orientation(), 6);
  EXPECT_TRUE(source->IsValid());
  EXPECT_EQ(cache.Read(source), codes);
  EXPECT_EQ(cache.spilled_count(), 0u);
  EXPECT_TRUE(cache.spill_directory().empty()) << "nothing is written within the budget";
}

TEST(ViewImageCache, AnImageOverTheBudgetIsSpilledAndReadBackFromTheSpillOnly) {
  const ScopedTempDirectory directory;
  const std::size_t image_bytes = 64 * 32 * 3;
  ViewImageCache cache(2 * image_bytes);
  cache.set_spill_directory(directory.path() / "spill");
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> sources;
  for (int index = 0; index < 4; ++index) {
    sources.push_back(
        cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, index)), {}));
  }
  ASSERT_TRUE(WaitForSpills(cache, 2));
  EXPECT_LE(cache.resident_bytes(), 2 * image_bytes);
  const std::shared_ptr<const domain::frame::RgbImage> first = cache.Read(sources[0]);
  ASSERT_NE(first, nullptr);
  EXPECT_EQ(first->width(), 64);
  EXPECT_EQ(first->height(), 32);
  EXPECT_TRUE(std::filesystem::exists(directory.path() / "spill" / "1.jpg"));
}

TEST(ViewImageCache, ImagesThatCannotBeSpilledStayInMemory) {
  const ScopedTempDirectory directory;
  const std::filesystem::path blocker = directory.path() / "file";
  ASSERT_TRUE(io::ImageWriter::Run(MakeCodes(8, 8, 1), directory.path() / "file.jpg"));
  std::filesystem::rename(directory.path() / "file.jpg", blocker);
  ViewImageCache cache(64 * 32 * 3);
  cache.set_spill_directory(blocker / "spill");
  std::vector<std::shared_ptr<const domain::frame::ViewImageSource>> sources;
  for (int index = 0; index < 4; ++index) {
    sources.push_back(
        cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, index)), {}));
  }
  EXPECT_FALSE(WaitForSpillsWithin(cache, 1, std::chrono::milliseconds(200)));
  for (const auto& source : sources) {
    EXPECT_NE(cache.Read(source), nullptr);
  }
  EXPECT_EQ(cache.entry_count(), 4u);
}

TEST(ViewImageCache, SavesAStoredImageAsAJpegWhetherInMemoryOrSpilled) {
  const ScopedTempDirectory directory;
  const std::size_t image_bytes = 64 * 32 * 3;
  ViewImageCache cache(image_bytes);
  cache.set_spill_directory(directory.path() / "spill");
  const std::shared_ptr<const domain::frame::ViewImageSource> spilled =
      cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, 1)), {});
  const std::shared_ptr<const domain::frame::ViewImageSource> resident =
      cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, 2)), {});
  ASSERT_TRUE(WaitForSpills(cache, 1));
  EXPECT_TRUE(cache.SaveImage(*spilled, directory.path() / "project" / "a.jpg"));
  EXPECT_TRUE(cache.SaveImage(*resident, directory.path() / "project" / "b.jpg"));
  EXPECT_FALSE(cache.SaveImage(domain::frame::ViewImageSource(), directory.path() / "c.jpg"));
  EXPECT_GT(std::filesystem::file_size(directory.path() / "project" / "a.jpg"), 0u);
  EXPECT_GT(std::filesystem::file_size(directory.path() / "project" / "b.jpg"), 0u);
}

TEST(ViewImageCache, AdoptsASavedImageFileByCopyingItAndNeverReadsTheFileAgain) {
  const ScopedTempDirectory directory;
  const domain::frame::RgbImage codes = MakeCodes(32, 16, 3);
  const std::filesystem::path saved = directory.path() / "project" / "saved.jpg";
  std::filesystem::create_directories(saved.parent_path());
  ASSERT_TRUE(io::ImageWriter::Run(codes, saved, 95));
  ViewImageCache cache(1 << 20);
  cache.set_spill_directory(directory.path() / "spill");
  domain::frame::ViewImageSource description = OrientedAs(6);
  description.set_width(32);
  description.set_height(16);
  const std::shared_ptr<const domain::frame::ViewImageSource> source =
      cache.AdoptFile(saved, description);
  ASSERT_NE(source, nullptr);
  EXPECT_EQ(source->kind(), domain::frame::ViewImageSourceKind::kStoredImage);
  EXPECT_EQ(source->orientation(), 6);
  EXPECT_TRUE(source->path().empty());
  EXPECT_EQ(cache.spilled_count(), 1u);
  std::filesystem::remove(saved);
  const std::shared_ptr<const domain::frame::RgbImage> read = cache.Read(source);
  ASSERT_NE(read, nullptr) << "the store reads its own copy";
  EXPECT_EQ(read->width(), 32);
  EXPECT_EQ(read->height(), 16);

  EXPECT_EQ(cache.AdoptFile(directory.path() / "missing.jpg", description), nullptr);
  EXPECT_EQ(cache.AdoptFile(saved, domain::frame::ViewImageSource()), nullptr)
      << "an image without a size is not adopted";
}

TEST(ViewImageCache, RemovesTheSpillFolderItMadeWhenItEnds) {
  std::filesystem::path spill;
  {
    ViewImageCache cache(64 * 32 * 3);
    const std::shared_ptr<const domain::frame::ViewImageSource> first =
        cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, 1)), {});
    const std::shared_ptr<const domain::frame::ViewImageSource> second =
        cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, 2)), {});
    ASSERT_TRUE(WaitForSpills(cache, 1));
    spill = cache.spill_directory();
    EXPECT_TRUE(std::filesystem::is_directory(spill));
    const ScopedTempDirectory owner_only;
    std::filesystem::permissions(owner_only.path(), std::filesystem::perms::owner_all);
    EXPECT_EQ(std::filesystem::status(spill).permissions(),
              std::filesystem::status(owner_only.path()).permissions());
  }
  EXPECT_FALSE(std::filesystem::exists(spill));
}

TEST(ViewImageCache, ReadsAStoredImageByItsIdFromMemoryOrTheSpill) {
  const ScopedTempDirectory directory;
  ViewImageCache cache(64 * 32 * 3);
  cache.set_spill_directory(directory.path() / "spill");
  const std::shared_ptr<const domain::frame::ViewImageSource> first =
      cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, 1)), {});
  const std::shared_ptr<const domain::frame::ViewImageSource> second =
      cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, 2)), {});
  ASSERT_TRUE(WaitForSpills(cache, 1));
  EXPECT_NE(cache.ReadStored(first->stored_id()), nullptr);
  EXPECT_NE(cache.ReadStored(second->stored_id()), nullptr);
  EXPECT_EQ(cache.ReadStored(999), nullptr);
}

TEST(ViewImageCache, AnImageNobodyHoldsAnyMoreLeavesTheMemoryAndItsSpillFileIsRemoved) {
  const ScopedTempDirectory directory;
  const std::size_t image_bytes = 64 * 32 * 3;
  ViewImageCache cache(image_bytes);
  cache.set_spill_directory(directory.path() / "spill");
  std::shared_ptr<const domain::frame::ViewImageSource> spilled =
      cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, 1)), {});
  std::shared_ptr<const domain::frame::ViewImageSource> resident =
      cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(64, 32, 2)), {});
  ASSERT_TRUE(WaitForSpills(cache, 1));
  const std::uint64_t spilled_id = spilled->stored_id();
  const std::uint64_t resident_id = resident->stored_id();
  const std::filesystem::path spill_file =
      directory.path() / "spill" / (std::to_string(spilled_id) + ".jpg");
  ASSERT_TRUE(std::filesystem::exists(spill_file));

  spilled.reset();
  resident.reset();
  EXPECT_EQ(cache.spilled_count(), 0u);
  EXPECT_EQ(cache.entry_count(), 0u);
  EXPECT_EQ(cache.resident_bytes(), 0u);
  EXPECT_FALSE(std::filesystem::exists(spill_file));
  EXPECT_EQ(cache.ReadStored(spilled_id), nullptr);
  EXPECT_EQ(cache.ReadStored(resident_id), nullptr);
}

TEST(ViewImageCache, ACopyOfTheSourceKeepsTheImageInTheStore) {
  ViewImageCache cache(1 << 20);
  std::shared_ptr<const domain::frame::ViewImageSource> source =
      cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(16, 8, 1)), {});
  const domain::frame::ViewImageSource copy = *source;
  source.reset();
  EXPECT_EQ(cache.entry_count(), 1u);
  EXPECT_NE(cache.ReadStored(copy.stored_id()), nullptr);
}

TEST(ViewImageCache, ASourceThatOutlivesTheStoreIsDroppedSafely) {
  std::shared_ptr<const domain::frame::ViewImageSource> source;
  {
    ViewImageCache cache(1 << 20);
    source = cache.Adopt(std::make_shared<const domain::frame::RgbImage>(MakeCodes(16, 8, 1)), {});
  }
  source.reset();
  SUCCEED();
}

}  // namespace phase::core::cache
