#include "apps/cli/cli_app.h"

#include <chrono>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "apps/cli/capture_files.h"
#include "apps/cli/cli_options_reader.h"
#include "apps/cli/dense_point_ply_file.h"
#include "apps/cli/reconstruction_steps.h"
#include "core/cache/view_image_cache.h"
#include "core/io/path/path_text_converter.h"

namespace phase::apps::cli {

int CliApp::Run(const std::vector<std::string>& arguments) {
  const CliOptionsReading reading = CliOptionsReader::Run(arguments);
  if (!reading.error().empty()) {
    std::cerr << "error: " << reading.error() << "\n\n" << CliOptionsReader::UsageText();
    return 2;
  }
  const CliOptions& options = reading.options();
  const auto start = std::chrono::steady_clock::now();
  try {
    switch (options.command()) {
      case CliCommand::kHelp:
        std::cout << CliOptionsReader::UsageText();
        return 0;
      case CliCommand::kExtract:
        Extract(options);
        break;
      case CliCommand::kSfm:
        Solve(options);
        break;
      case CliCommand::kDepth:
        Depth(options);
        break;
      case CliCommand::kTrain:
        Train(options);
        break;
      case CliCommand::kRun:
        RunAll(options);
        break;
    }
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << "\n";
    return 1;
  }
  const std::chrono::duration<double> seconds = std::chrono::steady_clock::now() - start;
  std::cout << "done in " << seconds.count() << " s\n";
  return 0;
}

void CliApp::Extract(const CliOptions& options) {
  const auto cache = std::make_shared<core::cache::ViewImageCache>();
  const auto frames = CaptureFiles::Read(options, *cache);
  const auto directory = CaptureFiles::FrameDirectory(options, options.output());
  CaptureFiles::WriteFrames(CaptureFiles::Index(frames, cache), directory);
  std::cout << "  " << frames.image_names().size() << " frames in "
            << core::io::PathTextConverter::Run(directory) << "\n";
}

void CliApp::Solve(const CliOptions& options) {
  ReconstructionSteps::SolvePoses(options, options.output(),
                                  std::make_shared<core::cache::ViewImageCache>());
  std::cout << "  dataset: " << core::io::PathTextConverter::Run(options.output()) << "\n";
}

void CliApp::Depth(const CliOptions& options) {
  const std::shared_ptr<core::cache::ViewImageCache> cache =
      std::make_shared<core::cache::ViewImageCache>();
  const SolvedDataset dataset = ReconstructionSteps::ReadDataset(options.dataset(), cache);
  const auto dense = ReconstructionSteps::EstimateDepth(options, dataset, cache);
  if (!dense) {
    throw std::runtime_error("No dense points were made.");
  }
  if (!DensePointPlyFile::Write(*dense->point_cloud(), dense->point_views()->spacing(),
                                options.output(), dataset.aligned_from_input())) {
    throw std::runtime_error("Could not write '" +
                             core::io::PathTextConverter::Run(options.output()) + "'.");
  }
  std::cout << "  points: " << core::io::PathTextConverter::Run(options.output()) << "\n";
}

void CliApp::Train(const CliOptions& options) {
  const std::shared_ptr<core::cache::ViewImageCache> cache =
      std::make_shared<core::cache::ViewImageCache>();
  const SolvedDataset dataset = ReconstructionSteps::ReadDataset(options.dataset(), cache);
  std::shared_ptr<domain::geometry::PointCloud> dense;
  float spacing = CliOptions::kDefaultPointSpacing_;
  if (!options.init_points().empty()) {
    dense = ReconstructionSteps::ReadDensePoints(options.init_points(), dataset);
    spacing = DensePointPlyFile::ReadPointSpacing(options.init_points()).value_or(spacing);
  }
  const domain::splat::GaussianSet initial =
      ReconstructionSteps::InitializeSplats(options, dataset, dense.get(), spacing);
  const TrainedSplats trained =
      ReconstructionSteps::OptimizeGaussians(options, initial, dataset, cache);
  ReconstructionSteps::WriteSplats(trained.gaussians(), options.output());
  std::cout << "  " << trained.gaussians().size()
            << " Gaussians: " << core::io::PathTextConverter::Run(options.output()) << "\n";
  if (trained.holdout_view_count() > 0) {
    std::cout << "  holdout (" << trained.holdout_view_count() << " views): PSNR "
              << trained.holdout_psnr() << " dB, SSIM " << trained.holdout_ssim() << "\n";
  }
}

void CliApp::RunAll(const CliOptions& options) {
  const std::filesystem::path& out = options.output();
  const auto cache = std::make_shared<core::cache::ViewImageCache>();
  const auto dataset = ReconstructionSteps::SolvePoses(options, out / "dataset", cache);
  std::shared_ptr<const domain::frame::PointSet> dense;
  if (options.estimates_depth()) {
    dense = ReconstructionSteps::EstimateDepth(options, dataset, cache);
    if (dense &&
        !DensePointPlyFile::Write(*dense->point_cloud(), dense->point_views()->spacing(),
                                  out / "dense_points.ply", dataset.aligned_from_input())) {
      throw std::runtime_error("Could not write '" +
                               core::io::PathTextConverter::Run(out / "dense_points.ply") + "'.");
    }
  }
  const domain::splat::GaussianSet initial = ReconstructionSteps::InitializeSplats(
      options, dataset, dense ? dense->point_cloud().get() : nullptr,
      dense ? dense->point_views()->spacing() : 0.0f);
  const TrainedSplats trained =
      ReconstructionSteps::OptimizeGaussians(options, initial, dataset, cache);
  ReconstructionSteps::WriteSplats(trained.gaussians(), out / "splats.ply");
  std::cout << "  " << trained.gaussians().size()
            << " Gaussians: " << core::io::PathTextConverter::Run(out / "splats.ply") << "\n";
  if (trained.holdout_view_count() > 0) {
    std::cout << "  holdout (" << trained.holdout_view_count() << " views): PSNR "
              << trained.holdout_psnr() << " dB, SSIM " << trained.holdout_ssim() << "\n";
  }
}

}  // namespace phase::apps::cli
