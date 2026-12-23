#include "core/geometry/optimization/optimization_memory_estimate_calculator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "core/module/reconstruction/training/gaussian_scene_optimizer.h"
#include "domain/frame/rgb_image.h"
#include "domain/splat/gaussian_set.h"

namespace phase::core::geometry {

static domain::frame::OptimizationView MakeView(int width, int height) {
  domain::frame::OptimizationView view;
  view.camera().set_width(width);
  view.camera().set_height(height);
  view.image().set_width(width);
  view.image().set_height(height);
  domain::frame::RgbImage codes;
  codes.set_width(width);
  codes.set_height(height);
  codes.pixels() = std::vector<std::uint8_t>(static_cast<std::size_t>(width) * height *
                                             domain::frame::RgbImage::kChannelCount_);
  view.image().set_codes(std::make_shared<const domain::frame::RgbImage>(std::move(codes)));
  return view;
}

static domain::splat::GaussianSet MakeSet(Eigen::Index count, int sh_degree) {
  domain::splat::GaussianSet set;
  set.set_sh_degree(sh_degree);
  set.positions().resize(count, 3);
  set.log_scales().resize(count, 3);
  set.rotations().resize(count, 4);
  set.logit_opacities().resize(count);
  set.sh_coefficients().resize(count, 3 * (sh_degree + 1) * (sh_degree + 1));
  return set;
}

TEST(OptimizationMemoryEstimateCalculator, EvaluatesTheDocumentedTerms) {
  const std::vector<domain::frame::OptimizationView> views = {MakeView(800, 533),
                                                              MakeView(400, 300)};
  domain::splat::OptimizationSettings settings;
  settings.set_max_gaussian_count(1000000);
  const OptimizationMemoryEstimate estimate =
      OptimizationMemoryEstimateCalculator::Run(MakeSet(32669, 3), views, settings);
  EXPECT_EQ(estimate.gaussian_count(), 1000000u);
  EXPECT_EQ(estimate.view_bytes(), (800u * 533u + 400u * 300u) * 3u + 800u * 533u * 12u);
  EXPECT_EQ(estimate.host_bytes_per_gaussian(), 59u * 4u * 4u + 512u);
  EXPECT_EQ(estimate.device_bytes_per_gaussian(),
            (136u + 36u) * 5u / 4u + 59u * 4u * 4u + 16u + 24u);
  EXPECT_EQ(estimate.tile_entry_bytes_per_gaussian(), 8u * (52u + 32u) * 5u / 4u);
  EXPECT_EQ(estimate.tile_entry_bytes_bound(), 0u);
  EXPECT_EQ(estimate.host_render_bytes(), 800u * 533u * 256u);
  EXPECT_EQ(estimate.device_render_bytes(), 800u * 533u * (40u + 144u) + (std::size_t{256} << 20));
}

TEST(OptimizationMemoryEstimateCalculator, CapNeverGoesBelowTheInitialCount) {
  const std::vector<domain::frame::OptimizationView> views = {MakeView(64, 48)};
  domain::splat::OptimizationSettings settings;
  settings.set_max_gaussian_count(0);
  EXPECT_EQ(
      OptimizationMemoryEstimateCalculator::Run(MakeSet(500, 0), views, settings).gaussian_count(),
      500u);
  settings.set_max_gaussian_count(100);
  EXPECT_EQ(
      OptimizationMemoryEstimateCalculator::Run(MakeSet(500, 0), views, settings).gaussian_count(),
      500u);
}

TEST(OptimizationMemoryEstimateCalculator, BudgetQueriesAreConsistent) {
  const std::vector<domain::frame::OptimizationView> views = {MakeView(800, 533)};
  domain::splat::OptimizationSettings settings;
  settings.set_max_gaussian_count(3000000);
  const OptimizationMemoryEstimate estimate =
      OptimizationMemoryEstimateCalculator::Run(MakeSet(1000, 3), views, settings);
  EXPECT_EQ(estimate.RequiredBytes(false),
            estimate.device_render_bytes() + 3000000u * (estimate.device_bytes_per_gaussian() +
                                                         estimate.tile_entry_bytes_per_gaussian()));
  EXPECT_EQ(estimate.RequiredBytes(true), estimate.RequiredBytes(false) + estimate.view_bytes() +
                                              estimate.host_render_bytes() +
                                              3000000u * estimate.host_bytes_per_gaussian());
  for (const auto& covers_host : {false, true}) {
    for (const auto& count : {std::size_t{0}, std::size_t{1}, std::size_t{123456}}) {
      const std::size_t budget = estimate.RequiredBytesAt(count, covers_host);
      EXPECT_EQ(estimate.LargestGaussianCountWithin(budget, covers_host), count);
      EXPECT_EQ(estimate.LargestGaussianCountWithin(budget + 1, covers_host), count);
    }
    EXPECT_EQ(estimate.LargestGaussianCountWithin(1, covers_host), 0u);
  }
}

TEST(OptimizationMemoryEstimateCalculator, AnEntryBoundIsHeldWhateverTheCount) {
  const std::vector<domain::frame::OptimizationView> views = {MakeView(1600, 1067)};
  domain::splat::OptimizationSettings settings;
  settings.set_max_gaussian_count(1000000);
  OptimizationMemoryBackend backend;
  backend.set_tile_entries_per_gaussian(40.5);
  const OptimizationMemoryEstimate unbounded =
      OptimizationMemoryEstimateCalculator::Run(MakeSet(1000, 3), views, settings, backend);
  EXPECT_EQ(unbounded.tile_entry_bytes_per_gaussian(), 4253u);
  backend.set_tile_entry_bytes_bound(std::size_t{512} << 20);
  const OptimizationMemoryEstimate bounded =
      OptimizationMemoryEstimateCalculator::Run(MakeSet(1000, 3), views, settings, backend);
  for (const auto& count : {std::size_t{0}, std::size_t{1000}, std::size_t{1000000}}) {
    EXPECT_EQ(bounded.RequiredBytesAt(count, false),
              bounded.device_render_bytes() + count * bounded.device_bytes_per_gaussian() +
                  (std::size_t{512} << 20));
  }
  EXPECT_LT(bounded.RequiredBytes(true), unbounded.RequiredBytes(true));
  for (const auto& covers_host : {false, true}) {
    for (const auto& count : {std::size_t{1}, std::size_t{1000}, std::size_t{900000}}) {
      const std::size_t budget = bounded.RequiredBytesAt(count, covers_host);
      EXPECT_EQ(bounded.LargestGaussianCountWithin(budget, covers_host), count);
      EXPECT_EQ(bounded.LargestGaussianCountWithin(budget - 1, covers_host), count - 1);
    }
  }
}

}  // namespace phase::core::geometry
