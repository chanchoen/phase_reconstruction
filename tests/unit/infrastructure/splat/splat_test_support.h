#ifndef TEST_UNIT_INFRASTRUCTURE_SPLAT_SPLAT_TEST_SUPPORT_H_
#define TEST_UNIT_INFRASTRUCTURE_SPLAT_SPLAT_TEST_SUPPORT_H_

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "test_support/uniform_sampler.h"

namespace phase::infrastructure::splat::test_support {

struct ShBasis {
  static constexpr float kDc_ = 0.28209479177387814f;
};

using ::phase::test_support::UniformSampler;

inline domain::frame::PinholeCamera MakeCamera(int width, int height, float focal_length) {
  domain::frame::PinholeCamera camera;
  camera.set_width(width);
  camera.set_height(height);
  camera.set_fx(focal_length);
  camera.set_fy(focal_length);
  camera.set_cx(0.5f * static_cast<float>(width));
  camera.set_cy(0.5f * static_cast<float>(height));
  return camera;
}

inline domain::frame::PinholeCamera MakeTiltedCamera(int width, int height, float focal_length) {
  domain::frame::PinholeCamera camera = MakeCamera(width, height, focal_length);
  camera.rotation_camera_from_world() =
      (Eigen::AngleAxisf(0.35f, Eigen::Vector3f(0.3f, 1.0f, -0.5f).normalized()) *
       Eigen::AngleAxisf(-0.25f, Eigen::Vector3f::UnitX()))
          .toRotationMatrix();
  camera.translation_camera_from_world() = Eigen::Vector3f(0.2f, -0.15f, 0.5f);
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
  gaussians->positions().conservativeResize(count, 3);
  gaussians->log_scales().conservativeResize(count, 3);
  gaussians->rotations().conservativeResize(count, 4);
  gaussians->logit_opacities().conservativeResize(count);
  gaussians->sh_coefficients().conservativeResize(count, gaussians->sh_coefficients().cols());
  gaussians->positions().row(row) = position.transpose();
  gaussians->log_scales().row(row).setConstant(std::log(scale));
  gaussians->rotations().row(row) = Eigen::RowVector4f(1.0f, 0.0f, 0.0f, 0.0f);
  gaussians->logit_opacities()(row) = std::log(opacity / (1.0f - opacity));
  gaussians->sh_coefficients().row(row).setZero();
  for (int channel = 0; channel < 3; ++channel) {
    gaussians->sh_coefficients()(row, channel) = (rgb(channel) - 0.5f) / ShBasis::kDc_;
  }
}

inline domain::splat::GaussianSet GenerateOverlappingScene(
    const domain::frame::PinholeCamera& camera, int count, int sh_degree, std::uint32_t seed) {
  UniformSampler sampler(seed);
  domain::splat::GaussianSet gaussians = MakeEmptySet(sh_degree);
  const Eigen::Index sh_columns = gaussians.sh_coefficients().cols();
  const float tan_half_x = 0.5f * static_cast<float>(camera.width()) / camera.fx();
  const float tan_half_y = 0.5f * static_cast<float>(camera.height()) / camera.fy();
  const Eigen::Matrix3f& rotation = camera.rotation_camera_from_world();
  const Eigen::Vector3f& translation = camera.translation_camera_from_world();
  Eigen::MatrixXf& positions = gaussians.positions();
  Eigen::MatrixXf& log_scales = gaussians.log_scales();
  Eigen::MatrixXf& rotations = gaussians.rotations();
  Eigen::VectorXf& logit_opacities = gaussians.logit_opacities();
  Eigen::MatrixXf& sh_coefficients = gaussians.sh_coefficients();
  for (int index = 0; index < count; ++index) {
    const float depth = sampler.Sample(1.5f, 6.0f);
    const float slope_x = sampler.Sample(-1.1f, 1.1f);
    const float slope_y = sampler.Sample(-1.1f, 1.1f);
    const Eigen::Vector3f point_camera(slope_x * tan_half_x * depth, slope_y * tan_half_y * depth,
                                       depth);
    Eigen::Vector3f position = rotation.transpose() * (point_camera - translation);
    if (index % 5 == 4) {
      position = positions.row(index - 1).transpose();
    }
    AppendGaussian(&gaussians, position, 1.0f, 0.5f, Eigen::Vector3f::Constant(0.5f));
    for (int axis = 0; axis < 3; ++axis) {
      log_scales(index, axis) = std::log(sampler.Sample(0.02f, 0.3f) * depth / 3.0f);
    }
    Eigen::Vector4f quaternion;
    for (int component = 0; component < 4; ++component) {
      quaternion(component) = sampler.Sample(-1.0f, 1.0f);
    }
    rotations.row(index) = quaternion.normalized().transpose();
    logit_opacities(index) = sampler.Sample(-2.0f, 5.0f);
    for (Eigen::Index column = 0; column < sh_columns; ++column) {
      const float magnitude = column < 3 ? 1.2f : 0.3f;
      sh_coefficients(index, column) = sampler.Sample(-magnitude, magnitude);
    }
  }
  const Eigen::Vector3f behind_camera =
      rotation.transpose() * (Eigen::Vector3f(0.0f, 0.0f, -2.0f) - translation);
  AppendGaussian(&gaussians, behind_camera, 0.5f, 0.9f, Eigen::Vector3f(1.0f, 0.0f, 0.0f));
  AppendGaussian(&gaussians, Eigen::Vector3f(std::numeric_limits<float>::quiet_NaN(), 0.0f, 3.0f),
                 0.5f, 0.9f, Eigen::Vector3f(0.0f, 1.0f, 0.0f));
  return gaussians;
}

inline void AppendOffFrustumGaussian(domain::splat::GaussianSet* gaussians,
                                     const domain::frame::PinholeCamera& camera) {
  const float depth = 3.3f;
  const float tan_half_fov_x = 0.5f * static_cast<float>(camera.width()) / camera.fx();
  const float slope_x =
      core::geometry::EwaProjectionOptions{}.frustum_margin() * tan_half_fov_x + 0.15f;
  const Eigen::Vector3f point_camera(slope_x * depth, 0.1f * depth, depth);
  AppendGaussian(gaussians,
                 camera.rotation_camera_from_world().transpose() *
                     (point_camera - camera.translation_camera_from_world()),
                 0.55f, 0.8f, Eigen::Vector3f(0.9f, 0.4f, 0.2f));
}

inline domain::frame::RenderedImage MakeRandomImageGradient(int width, int height,
                                                            std::uint32_t seed, bool with_alpha) {
  UniformSampler sampler(seed);
  domain::frame::RenderedImage gradient;
  Eigen::MatrixXf* channels[] = {&gradient.red(), &gradient.green(), &gradient.blue(),
                                 &gradient.alpha()};
  const int channel_count = with_alpha ? 4 : 3;
  for (int channel = 0; channel < channel_count; ++channel) {
    channels[channel]->resize(height, width);
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        (*channels[channel])(y, x) = sampler.Sample(-1.0f, 1.0f);
      }
    }
  }
  return gradient;
}

struct ImageDifference {
  float max_absolute = 0.0f;
  double mean_absolute = 0.0;
  float max_absolute_alpha = 0.0f;
};

inline ImageDifference CompareImages(const domain::frame::RenderedImage& left,
                                     const domain::frame::RenderedImage& right) {
  ImageDifference difference;
  const Eigen::MatrixXf* left_channels[] = {&left.red(), &left.green(), &left.blue(),
                                            &left.alpha()};
  const Eigen::MatrixXf* right_channels[] = {&right.red(), &right.green(), &right.blue(),
                                             &right.alpha()};
  double sum = 0.0;
  Eigen::Index sample_count = 0;
  for (int channel = 0; channel < 4; ++channel) {
    const Eigen::MatrixXf& left_channel = *left_channels[channel];
    const Eigen::MatrixXf& right_channel = *right_channels[channel];
    if (left_channel.rows() != right_channel.rows() ||
        left_channel.cols() != right_channel.cols() || !left_channel.allFinite() ||
        !right_channel.allFinite()) {
      difference.max_absolute = std::numeric_limits<float>::infinity();
      difference.mean_absolute = std::numeric_limits<double>::infinity();
      difference.max_absolute_alpha = std::numeric_limits<float>::infinity();
      return difference;
    }
    const Eigen::MatrixXf absolute = (left_channel - right_channel).cwiseAbs();
    difference.max_absolute = std::max(difference.max_absolute, absolute.maxCoeff());
    if (channel == 3) {
      difference.max_absolute_alpha = absolute.maxCoeff();
    }
    sum += absolute.cast<double>().sum();
    sample_count += absolute.size();
  }
  difference.mean_absolute = sample_count == 0 ? 0.0 : sum / static_cast<double>(sample_count);
  return difference;
}

inline std::string FormatScientific(double value) {
  char text[32];
  std::snprintf(text, sizeof(text), "%.3e", value);
  return text;
}

inline bool IsBitIdentical(const domain::frame::RenderedImage& left,
                           const domain::frame::RenderedImage& right) {
  const Eigen::MatrixXf* left_channels[] = {&left.red(), &left.green(), &left.blue(),
                                            &left.alpha()};
  const Eigen::MatrixXf* right_channels[] = {&right.red(), &right.green(), &right.blue(),
                                             &right.alpha()};
  for (int channel = 0; channel < 4; ++channel) {
    if (left_channels[channel]->rows() != right_channels[channel]->rows() ||
        left_channels[channel]->cols() != right_channels[channel]->cols() ||
        std::memcmp(left_channels[channel]->data(), right_channels[channel]->data(),
                    static_cast<std::size_t>(left_channels[channel]->size()) * sizeof(float)) !=
            0) {
      return false;
    }
  }
  return true;
}

}  // namespace phase::infrastructure::splat::test_support

#endif  // TEST_UNIT_INFRASTRUCTURE_SPLAT_SPLAT_TEST_SUPPORT_H_
