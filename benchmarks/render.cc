#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "apps/cli/reconstruction_steps.h"
#include "core/geometry/subset_selection/holdout_view_splitter.h"
#include "core/io/image/image_writer.h"
#include "core/io/ply/splat_ply_reader.h"
#include "domain/splat/render_settings.h"
#include "infrastructure/splat/training/splat_rasterizer_factory_with_vulkan.h"

namespace {
using namespace phase;
namespace fs = std::filesystem;

void Save(const domain::frame::RenderedImage& frame, const fs::path& file) {
  domain::frame::RgbImage rgb;
  rgb.set_width(static_cast<int>(frame.red().cols()));
  rgb.set_height(static_cast<int>(frame.red().rows()));
  rgb.pixels().resize(3ULL * rgb.width() * rgb.height());
  auto it = rgb.pixels().begin();
  for (int y = 0; y < rgb.height(); ++y) {
    for (int x = 0; x < rgb.width(); ++x) {
      for (float v : {frame.red()(y, x), frame.green()(y, x), frame.blue()(y, x)}) {
        *it++ = static_cast<std::uint8_t>(std::lround(255.0f * std::clamp(v, 0.0f, 1.0f)));
      }
    }
  }
  if (!core::io::ImageWriter::Run(rgb, file, 98))
    throw std::runtime_error("Image write failed");
}

void Render(const fs::path& run, const fs::path& path, const fs::path& out) {
  fs::create_directories(out);
  const auto cache = std::make_shared<core::cache::ViewImageCache>();
  const auto dataset = apps::cli::ReconstructionSteps::ReadDataset(run / "dataset", cache);
  const auto& loaded = dataset.loaded();
  const auto splats = core::io::SplatPlyReader::Run(run / "splats.ply");
  infrastructure::splat::SplatRasterizerFactoryWithVulkan factory;
  const auto renderer = factory.Create();
  if (!splats || !renderer)
    throw std::runtime_error("Cannot read splats or start Vulkan");
  auto render = [&](const domain::frame::PinholeCamera& camera, const fs::path& file) {
    domain::splat::RenderSettings settings;
    settings.set_image_width(camera.width());
    settings.set_image_height(camera.height());
    const auto result = renderer->Forward(*splats, camera, settings);
    if (!result)
      throw std::runtime_error("Rendering failed");
    Save(result->image(), file);
  };

  const auto split = core::geometry::HoldoutViewSplitter::Run(
      loaded.image_names(), loaded.views().size(), apps::cli::CliOptions::kDefaultHoldoutEveryNth_);
  std::ofstream names(out / "views.txt");
  size_t index = 0;
  for (auto i : split.holdout_indices()) {
    const auto& view = loaded.views()[i];
    const auto target = cache->Target(view);
    if (!target)
      throw std::runtime_error("Missing view target");
    const auto suffix = std::to_string(index++) + ".png";
    Save(*target, out / ("reference-" + suffix));
    render(view.camera(), out / ("prediction-" + suffix));
    names << loaded.image_names()[i] << "\n";
  }
  auto camera = loaded.views().at(0).camera();
  std::ofstream(out / "intrinsics.txt")
      << camera.fx() << " " << camera.fy() << " " << camera.cx() << " " << camera.cy() << "\n";
  // Each line is a world-to-camera rotation (row major) followed by the camera center.
  std::ifstream poses(path);
  int frame = 0;
  while (poses >> std::ws && poses.peek() != EOF) {
    auto& r = camera.rotation_camera_from_world();
    Eigen::Vector3f center;
    for (int y = 0; y < 3; ++y) {
      for (int x = 0; x < 3; ++x)
        poses >> r(y, x);
    }
    if (!(poses >> center.x() >> center.y() >> center.z()))
      throw std::runtime_error("Invalid camera");
    camera.translation_camera_from_world() = -r * center;
    render(camera, out / ("frame-" + std::to_string(frame++) + ".jpg"));
  }
  if (!frame)
    throw std::runtime_error("Empty path");
  std::cout << "Rendered " << frame << " frames and " << index << " held-out views.\n";
}
}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc != 4)
      throw std::runtime_error("Expected RUN_DIR PATH_FILE OUTPUT_DIR");
    Render(argv[1], argv[2], argv[3]);
    return 0;
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
}
