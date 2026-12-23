#ifndef TEST_UNIT_TEST_SUPPORT_CAPTURED_SCENE_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_CAPTURED_SCENE_TEST_SUPPORT_H_

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/metric/image_metric_calculator.h"
#include "core/io/image/image_writer.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "test_support/camera_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"
#include "test_support/random_gaussian_set_generator.h"
#include "test_support/sh_dc_color_converter.h"
#include "test_support/uniform_sampler.h"

namespace phase::test_support {

inline domain::frame::PinholeCamera MakeRingCamera(int width, int height, float focal_length,
                                                   float angle) {
  constexpr float kRingRadius = 3.0f;
  constexpr float kRingHeight = 1.2f;
  return MakeCameraLookingAtOrigin(
      width, height, focal_length,
      Eigen::Vector3f(kRingRadius * std::cos(angle), kRingRadius * std::sin(angle), kRingHeight));
}

inline domain::splat::RenderSettings MakeRenderSettings(
    const domain::frame::PinholeCamera& camera) {
  domain::splat::RenderSettings settings;
  settings.set_image_width(camera.width());
  settings.set_image_height(camera.height());
  return settings;
}

inline domain::splat::GaussianSet GenerateGroundTruth(int count, std::uint32_t seed) {
  UniformSampler sampler(seed);
  return RandomGaussianSetGenerator::Run(count, Eigen::Vector3f(0.7f, 0.7f, 0.4f), &sampler);
}

inline domain::frame::RgbImage QuantizeImage(const domain::frame::RenderedImage& image) {
  const int width = static_cast<int>(image.red().cols());
  const int height = static_cast<int>(image.red().rows());
  domain::frame::RgbImage quantized;
  quantized.set_width(width);
  quantized.set_height(height);
  std::vector<std::uint8_t>& pixels = quantized.pixels();
  pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
  const Eigen::MatrixXf* channels[] = {&image.red(), &image.green(), &image.blue()};
  std::size_t offset = 0;
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      for (int channel = 0; channel < 3; ++channel) {
        const float value = std::clamp((*channels[channel])(y, x), 0.0f, 1.0f);
        pixels[offset++] = static_cast<std::uint8_t>(std::lround(value * 255.0f));
      }
    }
  }
  return quantized;
}

class PoseModelTextWriter {
 public:
  void AddCamera(std::uint32_t camera_id, const std::string& model, int width, int height,
                 const std::vector<double>& params) {
    cameras_ << camera_id << ' ' << model << ' ' << width << ' ' << height;
    for (const auto& param : params) {
      cameras_ << ' ' << param;
    }
    cameras_ << '\n';
  }

  void AddPinholeCamera(std::uint32_t camera_id, const domain::frame::PinholeCamera& camera) {
    AddCamera(camera_id, "PINHOLE", camera.width(), camera.height(),
              {camera.fx(), camera.fy(), camera.cx(), camera.cy()});
  }

  void AddImage(std::uint32_t image_id, std::uint32_t camera_id, const std::string& name,
                const domain::frame::PinholeCamera& pose) {
    const Eigen::Quaterniond rotation(pose.rotation_camera_from_world().cast<double>());
    const Eigen::Vector3d translation = pose.translation_camera_from_world().cast<double>();
    images_ << image_id << ' ' << rotation.w() << ' ' << rotation.x() << ' ' << rotation.y() << ' '
            << rotation.z() << ' ' << translation.x() << ' ' << translation.y() << ' '
            << translation.z() << ' ' << camera_id << ' ' << name << "\n\n";
  }

  void AddPoint(std::uint64_t point_id, const Eigen::Vector3f& position,
                const Eigen::Vector3f& rgb) {
    points_ << point_id << ' ' << position.x() << ' ' << position.y() << ' ' << position.z();
    for (int channel = 0; channel < 3; ++channel) {
      points_ << ' ' << std::lround(std::clamp(rgb(channel), 0.0f, 1.0f) * 255.0f);
    }
    points_ << " 0.5\n";
  }

  void AddJitteredPoints(const domain::splat::GaussianSet& truth, float jitter_extent,
                         std::uint32_t seed) {
    UniformSampler sampler(seed);
    const Eigen::MatrixXf& positions = truth.positions();
    const Eigen::MatrixXf& sh_coefficients = truth.sh_coefficients();
    const Eigen::Index count = truth.size();
    for (Eigen::Index row = 0; row < count; ++row) {
      Eigen::Vector3f jitter;
      for (int axis = 0; axis < 3; ++axis) {
        jitter(axis) = sampler.Sample(-jitter_extent, jitter_extent);
      }
      Eigen::Vector3f rgb;
      for (int channel = 0; channel < 3; ++channel) {
        rgb(channel) = ShDcColorConverter::ToColor(sh_coefficients(row, channel));
      }
      AddPoint(static_cast<std::uint64_t>(row + 1), positions.row(row).transpose() + jitter, rgb);
    }
  }

  void Write(const std::filesystem::path& directory) const {
    std::filesystem::create_directories(directory);
    std::ofstream(directory / "cameras.txt", std::ios::binary) << cameras_.str();
    std::ofstream(directory / "images.txt", std::ios::binary) << images_.str();
    std::ofstream(directory / "points3D.txt", std::ios::binary) << points_.str();
  }

 private:
  static std::ostringstream MakeStream() {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::setprecision(17);
    return stream;
  }

  std::ostringstream cameras_ = MakeStream();
  std::ostringstream images_ = MakeStream();
  std::ostringstream points_ = MakeStream();
};

struct CapturedScene {
  domain::splat::GaussianSet truth;
  std::filesystem::path images_directory;
  std::filesystem::path model_directory;
  std::vector<domain::frame::PinholeCamera> photo_cameras;
  std::vector<domain::frame::PinholeCamera> held_out_cameras;
  std::vector<domain::frame::RenderedImage> held_out_targets;
};

struct CaptureSpec {
  int gaussian_count = 64;
  int photo_count = 8;
  int photo_width = 128;
  int photo_height = 96;
  float photo_focal_length = 120.0f;
  int held_out_count = 2;
  int held_out_width = 64;
  int held_out_height = 48;
  float point_jitter = 0.03f;
  std::uint32_t seed = 1;
};

inline CapturedScene CaptureScene(const CaptureSpec& spec, const std::filesystem::path& root) {
  CapturedScene scene;
  scene.truth = GenerateGroundTruth(spec.gaussian_count, spec.seed);
  scene.images_directory = root / "images";
  scene.model_directory = root / "sparse" / "0";
  std::filesystem::create_directories(scene.images_directory);
  PoseModelTextWriter writer;
  constexpr float kTwoPi = 6.283185307f;
  for (int index = 0; index < spec.photo_count; ++index) {
    const domain::frame::PinholeCamera camera =
        MakeRingCamera(spec.photo_width, spec.photo_height, spec.photo_focal_length,
                       kTwoPi * static_cast<float>(index) / static_cast<float>(spec.photo_count));
    const domain::frame::RenderedImage render =
        *core::geometry::SplatForwardRasterizerWithSorting::Run(scene.truth, camera,
                                                                MakeRenderSettings(camera));
    const std::string name = "photo_" + std::to_string(index) + ".png";
    core::io::ImageWriter::Run(QuantizeImage(render), scene.images_directory / name);
    writer.AddPinholeCamera(static_cast<std::uint32_t>(index + 1), camera);
    writer.AddImage(static_cast<std::uint32_t>(index + 1), static_cast<std::uint32_t>(index + 1),
                    name, camera);
    scene.photo_cameras.push_back(camera);
  }
  writer.AddJitteredPoints(scene.truth, spec.point_jitter, spec.seed + 1000u);
  writer.Write(scene.model_directory);

  const float held_out_focal_length = spec.photo_focal_length *
                                      static_cast<float>(spec.held_out_width) /
                                      static_cast<float>(spec.photo_width);
  for (int index = 0; index < spec.held_out_count; ++index) {
    const float angle =
        kTwoPi * (static_cast<float>(index) + 0.37f) / static_cast<float>(spec.held_out_count);
    const domain::frame::PinholeCamera camera =
        MakeRingCamera(spec.held_out_width, spec.held_out_height, held_out_focal_length, angle);
    scene.held_out_cameras.push_back(camera);
    scene.held_out_targets.push_back(*core::geometry::SplatForwardRasterizerWithSorting::Run(
        scene.truth, camera, MakeRenderSettings(camera)));
  }
  return scene;
}

inline domain::frame::RenderedImage RenderHeldOutView(const domain::splat::GaussianSet& gaussians,
                                                      const domain::frame::PinholeCamera& camera) {
  return *core::geometry::SplatForwardRasterizerWithSorting::Run(gaussians, camera,
                                                                 MakeRenderSettings(camera));
}

inline double MeanHeldOutPsnr(const domain::splat::GaussianSet& gaussians,
                              const CapturedScene& scene) {
  double sum = 0.0;
  for (std::size_t index = 0; index < scene.held_out_cameras.size(); ++index) {
    const domain::frame::PinholeCamera& camera = scene.held_out_cameras[index];
    const domain::frame::RenderedImage rendered = RenderHeldOutView(gaussians, camera);
    sum += core::geometry::ImageMetricCalculator::Run(rendered, scene.held_out_targets[index])
               ->peak_signal_to_noise_ratio();
  }
  return sum / static_cast<double>(scene.held_out_cameras.size());
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_CAPTURED_SCENE_TEST_SUPPORT_H_
