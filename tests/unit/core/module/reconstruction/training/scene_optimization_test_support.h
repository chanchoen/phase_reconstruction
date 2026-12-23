#ifndef TEST_UNIT_CORE_MODULE_RECONSTRUCTION_TRAINING_SCENE_OPTIMIZATION_TEST_SUPPORT_H_
#define TEST_UNIT_CORE_MODULE_RECONSTRUCTION_TRAINING_SCENE_OPTIMIZATION_TEST_SUPPORT_H_

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/ports/reconstruction/optimization_progress_reporter.h"
#include "domain/frame/optimization_view.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/iteration_report.h"
#include "domain/splat/optimization_settings.h"
#include "domain/splat/render_settings.h"
#include "test_support/code_view_test_support.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::module::test_support {

struct SceneOptimizationTestScene {
  static constexpr int kImageWidth_ = 16;
  static constexpr int kImageHeight_ = 12;
  static constexpr float kFocalLength_ = 20.0f;
  static constexpr int kGaussianCount_ = 8;

  domain::splat::GaussianSet truth;
  domain::splat::GaussianSet guess;
  std::vector<domain::frame::OptimizationView> views;
};

struct SceneOptimizationProgressRecorder final : public ports::OptimizationProgressReporter {
  void Report(float fraction) override { fractions.push_back(fraction); }
  void ReportIteration(const domain::splat::IterationReport& report, int max_iterations) override {
    reports.push_back(report);
    totals.push_back(max_iterations);
  }
  void ReportSnapshot(std::shared_ptr<const domain::splat::GaussianSet> gaussians,
                      int completed_iterations) override {
    snapshots.push_back(std::move(gaussians));
    snapshot_iterations.push_back(completed_iterations);
  }

  std::vector<float> fractions;
  std::vector<domain::splat::IterationReport> reports;
  std::vector<int> totals;
  std::vector<std::shared_ptr<const domain::splat::GaussianSet>> snapshots;
  std::vector<int> snapshot_iterations;
};

inline domain::splat::RenderSettings MakeTargetRenderSettings(
    const domain::frame::PinholeCamera& camera) {
  domain::splat::RenderSettings settings;
  settings.set_image_width(camera.width());
  settings.set_image_height(camera.height());
  settings.set_max_sh_degree(0);
  return settings;
}

inline SceneOptimizationTestScene MakeSceneOptimizationTestScene(int view_count) {
  SceneOptimizationTestScene scene;
  const domain::frame::PinholeCamera camera = geometry::test_support::MakeCamera(
      SceneOptimizationTestScene::kImageWidth_, SceneOptimizationTestScene::kImageHeight_,
      SceneOptimizationTestScene::kFocalLength_);
  scene.truth = geometry::test_support::GenerateRandomScene(
      camera, SceneOptimizationTestScene::kGaussianCount_, 0, 5);
  scene.guess = geometry::test_support::GenerateRandomScene(
      camera, SceneOptimizationTestScene::kGaussianCount_, 0, 6);
  for (int index = 0; index < view_count; ++index) {
    domain::frame::OptimizationView view;
    view.set_camera(camera);
    view.camera().translation_camera_from_world().x() = 0.05f * static_cast<float>(index);
    view.image() =
        phase::test_support::MakeCodeImage(*geometry::SplatForwardRasterizerWithSorting::Run(
            scene.truth, view.camera(), MakeTargetRenderSettings(view.camera())));
    scene.views.push_back(view);
  }
  return scene;
}

inline domain::splat::GaussianSetGradients MakeConstantGradients(
    const domain::splat::GaussianSet& gaussians, float value) {
  const Eigen::Index count = gaussians.size();
  domain::splat::GaussianSetGradients gradients;
  gradients.positions() = Eigen::MatrixXf::Constant(count, 3, value);
  gradients.log_scales() = Eigen::MatrixXf::Constant(count, 3, value);
  gradients.rotations() = Eigen::MatrixXf::Constant(count, 4, value);
  gradients.logit_opacities() = Eigen::VectorXf::Constant(count, value);
  gradients.sh_coefficients() =
      Eigen::MatrixXf::Constant(count, gaussians.sh_coefficients().cols(), value);
  return gradients;
}

}  // namespace phase::core::module::test_support

#endif  // TEST_UNIT_CORE_MODULE_RECONSTRUCTION_TRAINING_SCENE_OPTIMIZATION_TEST_SUPPORT_H_
