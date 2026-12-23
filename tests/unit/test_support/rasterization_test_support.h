#ifndef TEST_UNIT_TEST_SUPPORT_RASTERIZATION_TEST_SUPPORT_H_
#define TEST_UNIT_TEST_SUPPORT_RASTERIZATION_TEST_SUPPORT_H_

#include <cmath>
#include <cstdint>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "test_support/camera_test_support.h"
#include "test_support/uniform_sampler.h"

namespace phase::core::geometry::test_support {

struct ShBasis {
  static constexpr float kDc_ = 0.28209479177387814f;
};

using ::phase::test_support::MakeCamera;
using ::phase::test_support::UniformSampler;

inline domain::frame::PinholeCamera MakeTiltedCamera(int width, int height, float focal_length) {
  domain::frame::PinholeCamera camera = MakeCamera(width, height, focal_length);
  camera.rotation_camera_from_world() =
      (Eigen::AngleAxisf(0.3f, Eigen::Vector3f(0.2f, 1.0f, -0.4f).normalized()) *
       Eigen::AngleAxisf(-0.2f, Eigen::Vector3f::UnitX()))
          .toRotationMatrix();
  camera.translation_camera_from_world() = Eigen::Vector3f(0.15f, -0.1f, 0.4f);
  return camera;
}

inline domain::splat::RenderSettings MakeSettings(const domain::frame::PinholeCamera& camera) {
  domain::splat::RenderSettings settings;
  settings.set_image_width(camera.width());
  settings.set_image_height(camera.height());
  settings.set_background_rgb(Eigen::Vector3f(0.2f, 0.3f, 0.6f));
  return settings;
}

inline domain::splat::GaussianSet MakeEmptySet(int sh_degree) {
  domain::splat::GaussianSet gaussians;
  gaussians.set_sh_degree(sh_degree);
  const Eigen::Index sh_columns = 3 * (sh_degree + 1) * (sh_degree + 1);
  gaussians.positions().resize(0, 3);
  gaussians.log_scales().resize(0, 3);
  gaussians.rotations().resize(0, 4);
  gaussians.logit_opacities().resize(0);
  gaussians.sh_coefficients().resize(0, sh_columns);
  return gaussians;
}

inline void AppendGaussian(domain::splat::GaussianSet* gaussians, const Eigen::Vector3f& position,
                           float scale, float opacity, const Eigen::Vector3f& rgb) {
  const Eigen::Index row = gaussians->size();
  const Eigen::Index count = row + 1;
  Eigen::MatrixXf& positions = gaussians->positions();
  Eigen::MatrixXf& log_scales = gaussians->log_scales();
  Eigen::MatrixXf& rotations = gaussians->rotations();
  Eigen::VectorXf& logit_opacities = gaussians->logit_opacities();
  Eigen::MatrixXf& sh_coefficients = gaussians->sh_coefficients();
  positions.conservativeResize(count, 3);
  log_scales.conservativeResize(count, 3);
  rotations.conservativeResize(count, 4);
  logit_opacities.conservativeResize(count);
  sh_coefficients.conservativeResize(count, sh_coefficients.cols());
  positions.row(row) = position.transpose();
  log_scales.row(row).setConstant(std::log(scale));
  rotations.row(row) = Eigen::RowVector4f(1.0f, 0.0f, 0.0f, 0.0f);
  logit_opacities(row) = std::log(opacity / (1.0f - opacity));
  sh_coefficients.row(row).setZero();
  for (int channel = 0; channel < 3; ++channel) {
    sh_coefficients(row, channel) = (rgb(channel) - 0.5f) / ShBasis::kDc_;
  }
}

inline domain::splat::GaussianSet GenerateRandomScene(const domain::frame::PinholeCamera& camera,
                                                      int count, int sh_degree,
                                                      std::uint32_t seed) {
  UniformSampler sampler(seed);
  domain::splat::GaussianSet gaussians = MakeEmptySet(sh_degree);
  const Eigen::Index sh_columns = gaussians.sh_coefficients().cols();
  const float tan_half_x = 0.5f * static_cast<float>(camera.width()) / camera.fx();
  const float tan_half_y = 0.5f * static_cast<float>(camera.height()) / camera.fy();
  const Eigen::Matrix3f& rotation_camera_from_world = camera.rotation_camera_from_world();
  const Eigen::Vector3f& translation_camera_from_world = camera.translation_camera_from_world();
  Eigen::MatrixXf& log_scales = gaussians.log_scales();
  Eigen::MatrixXf& rotations = gaussians.rotations();
  Eigen::VectorXf& logit_opacities = gaussians.logit_opacities();
  Eigen::MatrixXf& sh_coefficients = gaussians.sh_coefficients();
  for (int index = 0; index < count; ++index) {
    const float depth =
        2.0f + 0.45f * static_cast<float>((index * 7) % count) + sampler.Sample(0.0f, 0.15f);
    const float slope_x = sampler.Sample(-0.6f, 0.6f) * tan_half_x;
    const float slope_y = sampler.Sample(-0.6f, 0.6f) * tan_half_y;
    const Eigen::Vector3f point_camera(slope_x * depth, slope_y * depth, depth);
    const Eigen::Vector3f position =
        rotation_camera_from_world.transpose() * (point_camera - translation_camera_from_world);
    Eigen::Vector3f log_scale;
    for (int axis = 0; axis < 3; ++axis) {
      log_scale(axis) = std::log(sampler.Sample(0.12f, 0.35f) * depth / 3.0f);
    }
    Eigen::Vector4f quaternion;
    for (int component = 0; component < 4; ++component) {
      quaternion(component) = sampler.Sample(-1.0f, 1.0f);
    }
    quaternion.normalize();

    AppendGaussian(&gaussians, position, 1.0f, 0.5f, Eigen::Vector3f::Constant(0.5f));
    log_scales.row(index) = log_scale.transpose();
    rotations.row(index) = quaternion.transpose();
    logit_opacities(index) = sampler.Sample(-0.5f, 2.5f);
    for (Eigen::Index column = 0; column < sh_columns; ++column) {
      const float magnitude = column < 3 ? 0.8f : 0.25f;
      sh_coefficients(index, column) = sampler.Sample(-magnitude, magnitude);
    }
  }
  return gaussians;
}

inline void AppendOffFrustumGaussian(domain::splat::GaussianSet* gaussians,
                                     const domain::frame::PinholeCamera& camera) {
  const float depth = 3.3f;
  const float tan_half_fov_x = 0.5f * static_cast<float>(camera.width()) / camera.fx();
  const float slope_x = geometry::EwaProjectionOptions{}.frustum_margin() * tan_half_fov_x + 0.15f;
  const Eigen::Vector3f point_camera(slope_x * depth, 0.1f * depth, depth);
  AppendGaussian(gaussians,
                 camera.rotation_camera_from_world().transpose() *
                     (point_camera - camera.translation_camera_from_world()),
                 0.55f, 0.8f, Eigen::Vector3f(0.9f, 0.4f, 0.2f));
  const Eigen::Index last = gaussians->size() - 1;
  gaussians->log_scales()(last, 1) = std::log(0.3f);
  gaussians->rotations().row(last) = Eigen::RowVector4f(0.9f, 0.1f, -0.3f, 0.2f).normalized();
  if (gaussians->sh_coefficients().cols() > 16) {
    gaussians->sh_coefficients()(last, 16) = 0.2f;
  }
}

inline domain::frame::RenderedImage MakeRandomImage(int width, int height, bool with_alpha,
                                                    std::uint32_t seed) {
  UniformSampler sampler(seed);
  domain::frame::RenderedImage image;
  Eigen::MatrixXf& red = image.red();
  Eigen::MatrixXf& green = image.green();
  Eigen::MatrixXf& blue = image.blue();
  Eigen::MatrixXf& alpha = image.alpha();
  red.resize(height, width);
  green.resize(height, width);
  blue.resize(height, width);
  if (with_alpha) {
    alpha.resize(height, width);
  }
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      red(y, x) = sampler.Sample(-1.0f, 1.0f);
      green(y, x) = sampler.Sample(-1.0f, 1.0f);
      blue(y, x) = sampler.Sample(-1.0f, 1.0f);
      if (with_alpha) {
        alpha(y, x) = sampler.Sample(-1.0f, 1.0f);
      }
    }
  }
  return image;
}

inline double WeightedSum(const domain::frame::RenderedImage& image,
                          const domain::frame::RenderedImage& weights) {
  const Eigen::MatrixXf& red = image.red();
  const Eigen::MatrixXf& green = image.green();
  const Eigen::MatrixXf& blue = image.blue();
  const Eigen::MatrixXf& alpha = image.alpha();
  const Eigen::MatrixXf& red_weights = weights.red();
  const Eigen::MatrixXf& green_weights = weights.green();
  const Eigen::MatrixXf& blue_weights = weights.blue();
  const Eigen::MatrixXf& alpha_weights = weights.alpha();
  double sum = 0.0;
  for (Eigen::Index col = 0; col < red.cols(); ++col) {
    for (Eigen::Index row = 0; row < red.rows(); ++row) {
      sum += static_cast<double>(red_weights(row, col)) * red(row, col) +
             static_cast<double>(green_weights(row, col)) * green(row, col) +
             static_cast<double>(blue_weights(row, col)) * blue(row, col);
      if (alpha_weights.size() > 0) {
        sum += static_cast<double>(alpha_weights(row, col)) * alpha(row, col);
      }
    }
  }
  return sum;
}

}  // namespace phase::core::geometry::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_RASTERIZATION_TEST_SUPPORT_H_
