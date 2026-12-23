#ifndef TEST_UNIT_CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_LOADING_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_LOADING_TEST_SUPPORT_H_

#include <cmath>
#include <optional>
#include <stop_token>
#include <utility>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/cache/view_image_cache.h"
#include "core/ports/common/progress_reporter.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "test_support/captured_scene_test_support.h"
#include "test_support/scoped_temp_directory.h"

namespace phase::core::module::test_support {

using ::phase::test_support::PoseModelTextWriter;
using ::phase::test_support::QuantizeImage;
using ::phase::test_support::ScopedTempDirectory;

class StoppingProgressReporter final : public ports::ProgressReporter {
 public:
  explicit StoppingProgressReporter(std::stop_source stop_source)
      : stop_source_(std::move(stop_source)) {}

  void Report(float fraction) override {
    fractions_.push_back(fraction);
    stop_source_.request_stop();
  }

  const std::vector<float>& fractions() const { return fractions_; }

 private:
  std::stop_source stop_source_;
  std::vector<float> fractions_;
};

inline std::optional<domain::frame::RenderedImage> TargetOf(
    const domain::frame::OptimizationView& view,
    cache::ViewImageCache* view_image_cache = nullptr) {
  cache::ViewImageCache uncached(1);
  return (view_image_cache != nullptr ? view_image_cache : &uncached)->Target(view);
}

inline domain::splat::GaussianSet MakeEmptySet(int sh_degree) {
  domain::splat::GaussianSet gaussians;
  gaussians.set_sh_degree(sh_degree);
  gaussians.positions().resize(0, 3);
  gaussians.log_scales().resize(0, 3);
  gaussians.rotations().resize(0, 4);
  gaussians.logit_opacities().resize(0);
  gaussians.sh_coefficients().resize(0, 3 * (sh_degree + 1) * (sh_degree + 1));
  return gaussians;
}

inline void AppendGaussian(domain::splat::GaussianSet* gaussians, const Eigen::Vector3f& position,
                           float scale, float opacity, const Eigen::Vector3f& rgb) {
  constexpr float kShDc = 0.28209479177387814f;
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
    gaussians->sh_coefficients()(row, channel) = (rgb(channel) - 0.5f) / kShDc;
  }
}

inline domain::frame::PinholeCamera MakeOrbitCamera(int width, int height, float focal_length,
                                                    float angle, float radius) {
  domain::frame::PinholeCamera camera;
  camera.set_width(width);
  camera.set_height(height);
  camera.set_fx(focal_length);
  camera.set_fy(focal_length);
  camera.set_cx(0.5f * static_cast<float>(width));
  camera.set_cy(0.5f * static_cast<float>(height));
  const Eigen::Vector3f center(radius * std::cos(angle), radius * std::sin(angle), 0.8f);
  const Eigen::Vector3f forward = (-center).normalized();
  const Eigen::Vector3f right = forward.cross(Eigen::Vector3f::UnitZ()).normalized();
  const Eigen::Vector3f down = forward.cross(right);
  camera.rotation_camera_from_world().row(0) = right.transpose();
  camera.rotation_camera_from_world().row(1) = down.transpose();
  camera.rotation_camera_from_world().row(2) = forward.transpose();
  camera.translation_camera_from_world() = -camera.rotation_camera_from_world() * center;
  return camera;
}

}  // namespace phase::core::module::test_support

#endif  // TEST_UNIT_CORE_MODULE_RECONSTRUCTION_VIEW_LOADING_VIEW_LOADING_TEST_SUPPORT_H_
