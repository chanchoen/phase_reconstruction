#include <chrono>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "apps/cli/cli_options_reader.h"
#include "apps/cli/dense_point_ply_file.h"
#include "apps/cli/reconstruction_steps.h"
#include "core/geometry/optimization/optimization_quality_settings_calculator.h"
#include "core/geometry/subset_selection/holdout_view_splitter.h"
#include "core/module/reconstruction/training/gaussian_scene_optimizer.h"
#include "core/module/reconstruction/training/render_quality_evaluator.h"
#include "infrastructure/progress/progress_reporter_with_stream.h"
#include "infrastructure/splat/training/splat_rasterizer_factory_with_vulkan.h"

namespace {
using namespace phase;
using namespace phase::apps::cli;
using Clock = std::chrono::steady_clock;

template <typename T>
void Metric(const char* name, T value) {
  std::cout << "metric " << name << " " << std::setprecision(12) << value << std::endl;
}

double Seconds(Clock::time_point start) {
  return std::chrono::duration<double>(Clock::now() - start).count();
}

void Run(const CliOptions& options) {
  const auto& out = options.output();
  std::filesystem::create_directories(out);
  const auto cache = std::make_shared<core::cache::ViewImageCache>();
  const bool solve = options.command() == CliCommand::kRun;
  const auto start = Clock::now();
  const auto dataset = solve ? ReconstructionSteps::SolvePoses(options, out / "dataset", cache)
                             : ReconstructionSteps::ReadDataset(options.dataset(), cache);
  Metric(solve ? "pose_pipeline_s" : "load_s", Seconds(start));
  const auto& loaded = dataset.loaded();
  Metric("registered", dataset.model()->images().size());
  Metric("sparse", dataset.model()->point_positions().rows());
  const auto split = core::geometry::HoldoutViewSplitter::Run(
      loaded.image_names(), loaded.views().size(), options.holdout_every_nth());
  if (split.holdout_indices().empty() || split.optimization_indices().empty()) {
    throw std::runtime_error("No valid validation split");
  }

  // Pose estimation uses the full capture. No evaluation image enters depth fitting or training.
  SolvedDataset training;
  training.set_model(dataset.model());
  for (auto index : split.optimization_indices()) {
    training.loaded().views().push_back(loaded.views()[index]);
    training.loaded().image_names().push_back(loaded.image_names()[index]);
  }
  std::vector<domain::frame::OptimizationView> test;
  std::ofstream names(out / "holdout.txt");
  for (auto index : split.holdout_indices()) {
    test.push_back(loaded.views()[index]);
    names << loaded.image_names()[index] << "\n";
  }
  names.close();
  if (!names)
    throw std::runtime_error("Cannot save holdout names");
  Metric("training", training.loaded().views().size());
  Metric("holdout", test.size());
  Metric("width", test.front().camera().width());
  Metric("height", test.front().camera().height());

  std::shared_ptr<const domain::frame::PointSet> depth;
  if (options.estimates_depth()) {
    const auto begin = Clock::now();
    depth = ReconstructionSteps::EstimateDepth(options, training, cache);
    if (!depth || !depth->size())
      throw std::runtime_error("Depth was requested but unavailable");
    Metric("depth_s", Seconds(begin));
    Metric("dense", depth->size());
    if (!DensePointPlyFile::Write(*depth->point_cloud(), depth->point_views()->spacing(),
                                  out / "dense_points.ply", dataset.aligned_from_input())) {
      throw std::runtime_error("Cannot save points");
    }
  }
  const auto init = Clock::now();
  const auto gaussians = ReconstructionSteps::InitializeSplats(
      options, training, depth ? depth->point_cloud().get() : nullptr,
      depth ? depth->point_views()->spacing() : 0.0f);
  Metric("init_s", Seconds(init));
  Metric("initial", gaussians.size());
  const auto settings = core::geometry::OptimizationQualitySettingsCalculator::Run(
      options.quality(), training.loaded().views().size(),
      static_cast<std::size_t>(options.iterations_per_image()),
      domain::splat::OptimizationSettings());
  Metric("iterations", settings.max_iterations());
  infrastructure::splat::SplatRasterizerFactoryWithVulkan factory;
  auto rasterizer = factory.Create();
  if (!rasterizer)
    throw std::runtime_error("Vulkan initialization failed");
  const auto train = Clock::now();
  const auto optimized = core::module::GaussianSceneOptimizer::Run(
      gaussians, training.loaded().views(), settings, rasterizer, cache, {},
      std::make_shared<infrastructure::progress::ProgressReporterWithStream>(&std::cout, "train"));
  if (!optimized || optimized->stop() != core::module::SceneOptimizationStop::kCompleted) {
    throw std::runtime_error(optimized ? optimized->stop_message() : "Optimization failed");
  }
  Metric("train_s", Seconds(train));
  Metric("gaussians", optimized->gaussians().size());
  const auto evaluation = Clock::now();
  auto scores =
      core::module::RenderQualityEvaluator::Run(optimized->gaussians(), test, *rasterizer, *cache);
  if (!scores || scores->failure())
    throw std::runtime_error("Holdout evaluation failed");
  Metric("evaluation_s", Seconds(evaluation));
  Metric("psnr", scores->mean_peak_signal_to_noise_ratio());
  Metric("ssim", scores->mean_structural_similarity());
  ReconstructionSteps::WriteSplats(optimized->gaussians(), out / "splats.ply");
  Metric("pipeline_s", Seconds(start));
}
}  // namespace

int main(int argc, char** argv) {
  try {
    const auto reading =
        phase::apps::cli::CliOptionsReader::Run(std::vector<std::string>(argv + 1, argv + argc));
    if (!reading.error().empty())
      throw std::runtime_error(reading.error());
    const auto cmd = reading.options().command();
    if (cmd != phase::apps::cli::CliCommand::kRun && cmd != phase::apps::cli::CliCommand::kTrain) {
      throw std::runtime_error("Use run --images DIR or train --dataset DIR with --out DIR");
    }
    Run(reading.options());
  } catch (const std::exception& e) {
    std::cerr << "Benchmark failed: " << e.what() << "\n";
    return 1;
  }
}
