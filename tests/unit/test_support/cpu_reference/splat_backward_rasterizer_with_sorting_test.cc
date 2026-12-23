#include "test_support/cpu_reference/splat_backward_rasterizer_with_sorting.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

#include "core/geometry/splatting/ewa_projection_calculator.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "test_support/cpu_reference/loss_calculator_with_l1.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/rasterization_test_support.h"

namespace phase::core::geometry {

struct FiniteDifferenceSetup {
  static constexpr int kWidth_ = 24;
  static constexpr int kHeight_ = 18;
  static constexpr float kFocalLength_ = 26.0f;
  static constexpr float kStep_ = 1e-3f;
  static constexpr double kRelativeTolerance_ = 1e-2;
  static constexpr double kAbsoluteTolerance_ = 1e-5;
};

enum class Parameter { kPosition, kLogScale, kRotation, kLogitOpacity, kShCoefficient };

static const char* ParameterName(Parameter parameter) {
  switch (parameter) {
    case Parameter::kPosition:
      return "position";
    case Parameter::kLogScale:
      return "log_scale";
    case Parameter::kRotation:
      return "rotation";
    case Parameter::kLogitOpacity:
      return "logit_opacity";
    case Parameter::kShCoefficient:
      return "sh_coefficient";
  }
  return "unknown";
}

static int ComponentCount(const domain::splat::GaussianSet& gaussians, Parameter parameter) {
  switch (parameter) {
    case Parameter::kPosition:
    case Parameter::kLogScale:
      return 3;
    case Parameter::kRotation:
      return 4;
    case Parameter::kLogitOpacity:
      return 1;
    case Parameter::kShCoefficient:
      return static_cast<int>(gaussians.sh_coefficients().cols());
  }
  return 0;
}

static float& ParameterValue(domain::splat::GaussianSet* gaussians, Parameter parameter,
                             Eigen::Index index, int component) {
  switch (parameter) {
    case Parameter::kPosition:
      return gaussians->positions()(index, component);
    case Parameter::kLogScale:
      return gaussians->log_scales()(index, component);
    case Parameter::kRotation:
      return gaussians->rotations()(index, component);
    case Parameter::kLogitOpacity:
      return gaussians->logit_opacities()(index);
    case Parameter::kShCoefficient:
      break;
  }
  return gaussians->sh_coefficients()(index, component);
}

static float AnalyticValue(const domain::splat::GaussianSetGradients& gradients,
                           Parameter parameter, Eigen::Index index, int component) {
  switch (parameter) {
    case Parameter::kPosition:
      return gradients.positions()(index, component);
    case Parameter::kLogScale:
      return gradients.log_scales()(index, component);
    case Parameter::kRotation:
      return gradients.rotations()(index, component);
    case Parameter::kLogitOpacity:
      return gradients.logit_opacities()(index);
    case Parameter::kShCoefficient:
      break;
  }
  return gradients.sh_coefficients()(index, component);
}

struct FiniteDifferenceSummary {
  int checked = 0;
  int passed = 0;
  int nonzero = 0;
  int refined = 0;
  double worst_relative_error = 0.0;
  double worst_absolute_error = 0.0;
};

class FiniteDifferenceChecker {
 public:
  FiniteDifferenceChecker(const domain::splat::GaussianSet& gaussians,
                          const domain::frame::PinholeCamera& camera,
                          const domain::splat::RenderSettings& settings)
      : gaussians_(gaussians), camera_(camera), settings_(settings) {
    weights_ = test_support::MakeRandomImage(camera.width(), camera.height(), true, 1234u);
    const float normalization = 1.0f / static_cast<float>(camera.width() * camera.height());
    weights_.red() *= normalization;
    weights_.green() *= normalization;
    weights_.blue() *= normalization;
    weights_.alpha() *= normalization;
    gradients_ = *SplatBackwardRasterizerWithSorting::Run(gaussians_, camera_, settings_, weights_);
    base_loss_ = Loss(gaussians_);
  }

  const domain::splat::GaussianSetGradients& gradients() const { return gradients_; }

  FiniteDifferenceSummary CheckAll(const std::string& label) {
    FiniteDifferenceSummary summary;
    for (const auto& parameter : {Parameter::kPosition, Parameter::kLogScale, Parameter::kRotation,
                                  Parameter::kLogitOpacity, Parameter::kShCoefficient}) {
      for (Eigen::Index index = 0; index < gaussians_.size(); ++index) {
        for (int component = 0; component < ComponentCount(gaussians_, parameter); ++component) {
          Check(label, parameter, index, component, &summary);
        }
      }
    }
    return summary;
  }

  void Check(const std::string& label, Parameter parameter, Eigen::Index index, int component,
             FiniteDifferenceSummary* summary) {
    int refinements = 0;
    const double numeric = Differentiate(parameter, index, component, &refinements);
    const double analytic = AnalyticValue(gradients_, parameter, index, component);
    const double error = std::abs(analytic - numeric);
    const double magnitude = std::max(std::abs(analytic), std::abs(numeric));
    const bool passed = error <= FiniteDifferenceSetup::kRelativeTolerance_ * magnitude +
                                     FiniteDifferenceSetup::kAbsoluteTolerance_;
    ++summary->checked;
    summary->passed += passed ? 1 : 0;
    summary->refined += refinements > 0 ? 1 : 0;
    summary->worst_absolute_error = std::max(summary->worst_absolute_error, error);
    if (magnitude > FiniteDifferenceSetup::kAbsoluteTolerance_) {
      ++summary->nonzero;
      summary->worst_relative_error = std::max(summary->worst_relative_error, error / magnitude);
    }
    EXPECT_TRUE(passed) << label << " " << ParameterName(parameter) << "[" << index << "]["
                        << component << "] analytic=" << analytic << " numeric=" << numeric
                        << " refinements=" << refinements;
  }

 private:
  static constexpr int kMaxRefinements_ = 5;
  static constexpr double kOneSidedConsistency_ = 0.1;

  double Loss(const domain::splat::GaussianSet& gaussians) const {
    return test_support::WeightedSum(
        *SplatForwardRasterizerWithSorting::Run(gaussians, camera_, settings_), weights_);
  }

  double Differentiate(Parameter parameter, Eigen::Index index, int component,
                       int* refinements) const {
    domain::splat::GaussianSet perturbed = gaussians_;
    float& value = ParameterValue(&perturbed, parameter, index, component);
    const float original = value;
    float step = FiniteDifferenceSetup::kStep_;
    for (int refinement = 0;; ++refinement) {
      value = original + step;
      const float plus_value = value;
      const double plus_loss = Loss(perturbed);
      value = original - step;
      const float minus_value = value;
      const double minus_loss = Loss(perturbed);
      value = original;
      const double forward =
          (plus_loss - base_loss_) / (static_cast<double>(plus_value) - original);
      const double backward =
          (base_loss_ - minus_loss) / (static_cast<double>(original) - minus_value);
      const double one_sided_gap = std::abs(forward - backward);
      const double one_sided_magnitude = std::max(std::abs(forward), std::abs(backward));
      if (one_sided_gap <= kOneSidedConsistency_ * one_sided_magnitude +
                               FiniteDifferenceSetup::kAbsoluteTolerance_ ||
          refinement == kMaxRefinements_) {
        *refinements = refinement;
        return (plus_loss - minus_loss) / (static_cast<double>(plus_value) - minus_value);
      }
      step *= 0.5f;
    }
  }

  domain::splat::GaussianSet gaussians_;
  domain::frame::PinholeCamera camera_;
  domain::splat::RenderSettings settings_;
  domain::frame::RenderedImage weights_;
  domain::splat::GaussianSetGradients gradients_;
  double base_loss_ = 0.0;
};

static void PrintSummary(const std::string& label, const FiniteDifferenceSummary& summary) {
  std::printf(
      "[ FD ] %s: %d/%d passed, %d non-negligible, %d step-refined, worst relative error %.3g, "
      "worst absolute error %.3g\n",
      label.c_str(), summary.passed, summary.checked, summary.nonzero, summary.refined,
      summary.worst_relative_error, summary.worst_absolute_error);
}

static domain::splat::GaussianSet MakeFiniteDifferenceScene(
    const domain::frame::PinholeCamera& camera) {
  domain::splat::GaussianSet gaussians = test_support::GenerateRandomScene(camera, 6, 3, 20261014u);
  test_support::AppendOffFrustumGaussian(&gaussians, camera);
  return gaussians;
}

TEST(SplatBackwardRasterizerWithSortingTest, MatchesCentralDifferencesOnEveryParameter) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
      FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const domain::splat::GaussianSet gaussians = MakeFiniteDifferenceScene(camera);

  domain::splat::RasterizationCache cache;
  SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  for (const auto& splat : cache.projected_splats()) {
    ASSERT_TRUE(splat.is_visible());
  }

  FiniteDifferenceChecker checker(gaussians, camera, settings);
  const std::string label = "mip";
  const FiniteDifferenceSummary summary = checker.CheckAll(label);
  PrintSummary(label, summary);
  EXPECT_EQ(summary.passed, summary.checked);
  EXPECT_GT(summary.nonzero, summary.checked / 2);
}

static bool AllZero(const domain::splat::GaussianSetGradients& gradients, Eigen::Index index) {
  return gradients.positions().row(index).isZero(0.0f) &&
         gradients.log_scales().row(index).isZero(0.0f) &&
         gradients.rotations().row(index).isZero(0.0f) &&
         gradients.logit_opacities()(index) == 0.0f &&
         gradients.sh_coefficients().row(index).isZero(0.0f) &&
         gradients.mean_pixels().row(index).isZero(0.0f);
}

TEST(SplatBackwardRasterizerWithSorting, CulledGaussiansReceiveZeroGradient) {
  const domain::frame::PinholeCamera camera =
      test_support::MakeCamera(FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
                               FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::GenerateRandomScene(camera, 3, 2, 99u);
  const Eigen::Index behind_camera = gaussians.size();
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, -2.0f), 0.5f, 0.9f,
                               Eigen::Vector3f(1.0f, 0.0f, 0.0f));
  const Eigen::Index off_image = gaussians.size();
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(5.0f, 0.0f, 2.0f), 0.05f, 0.9f,
                               Eigen::Vector3f(0.0f, 1.0f, 0.0f));
  const Eigen::Index inside_near_plane = gaussians.size();
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.0f, 0.0f, 0.005f), 0.01f, 0.9f,
                               Eigen::Vector3f(0.0f, 0.0f, 1.0f));

  domain::splat::RasterizationCache cache;
  SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  FiniteDifferenceChecker checker(gaussians, camera, settings);
  FiniteDifferenceSummary summary;
  for (const auto& culled : {behind_camera, off_image, inside_near_plane}) {
    ASSERT_FALSE(cache.projected_splats()[static_cast<std::size_t>(culled)].is_visible());
    EXPECT_TRUE(AllZero(checker.gradients(), culled)) << culled;
    for (int axis = 0; axis < 3; ++axis) {
      checker.Check("culled", Parameter::kPosition, culled, axis, &summary);
      checker.Check("culled", Parameter::kLogScale, culled, axis, &summary);
    }
    checker.Check("culled", Parameter::kLogitOpacity, culled, 0, &summary);
  }
  EXPECT_EQ(summary.passed, summary.checked);
  EXPECT_EQ(summary.nonzero, 0);
  for (Eigen::Index visible = 0; visible < 3; ++visible) {
    EXPECT_FALSE(AllZero(checker.gradients(), visible)) << visible;
  }
}

TEST(SplatBackwardRasterizerWithSortingTest, MatchesCentralDifferencesWithEarlyOut) {
  const domain::frame::PinholeCamera camera =
      test_support::MakeCamera(FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
                               FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::GenerateRandomScene(camera, 3, 1, 4242u);
  for (const auto& row : {Eigen::Index{0}, Eigen::Index{1}, Eigen::Index{2}}) {
    gaussians.positions().row(row).z() += 3.0f;
  }
  const std::vector<Eigen::Vector3f> front_positions = {Eigen::Vector3f(0.05f, -0.03f, 1.5f),
                                                        Eigen::Vector3f(-0.06f, 0.02f, 1.8f),
                                                        Eigen::Vector3f(0.02f, 0.05f, 2.1f)};
  for (const auto& position : front_positions) {
    test_support::AppendGaussian(&gaussians, position, 0.6f, 0.985f,
                                 Eigen::Vector3f(0.7f, 0.4f, 0.3f));
  }
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.1f, 0.0f, 4.0f), 0.4f, 0.8f,
                               Eigen::Vector3f(0.2f, 0.8f, 0.5f));
  gaussians.log_scales()(3, 0) = std::log(0.4f);
  gaussians.rotations().row(4) = Eigen::RowVector4f(0.95f, 0.2f, 0.1f, -0.2f).normalized();

  domain::splat::RasterizationCache cache;
  SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  int truncated_pixels = 0;
  int untruncated_covered_pixels = 0;
  for (std::size_t pixel = 0; pixel < cache.processed_counts().size(); ++pixel) {
    const int listed = cache.pixel_list_offsets()[pixel + 1] - cache.pixel_list_offsets()[pixel];
    truncated_pixels += cache.processed_counts()[pixel] < listed ? 1 : 0;
    untruncated_covered_pixels += (listed > 3 && cache.processed_counts()[pixel] == listed) ? 1 : 0;
  }
  EXPECT_GT(truncated_pixels, 10);
  EXPECT_GT(untruncated_covered_pixels, 10);

  FiniteDifferenceChecker checker(gaussians, camera, settings);
  const std::string label = std::string("early-out ") + "mip";
  const FiniteDifferenceSummary summary = checker.CheckAll(label);
  PrintSummary(label, summary);
  EXPECT_EQ(summary.passed, summary.checked);
}

TEST(SplatBackwardRasterizerWithSorting, CachedAndRecomputedGradientsAreIdentical) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
      FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const domain::splat::GaussianSet gaussians = test_support::GenerateRandomScene(camera, 5, 3, 5u);
  const domain::frame::RenderedImage weights = test_support::MakeRandomImage(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_, false, 6u);
  domain::splat::RasterizationCache cache;
  SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  const domain::splat::GaussianSetGradients cached =
      *SplatBackwardRasterizerWithSorting::Run(gaussians, camera, settings, cache, weights);
  const domain::splat::GaussianSetGradients recomputed =
      *SplatBackwardRasterizerWithSorting::Run(gaussians, camera, settings, weights);
  EXPECT_TRUE(cached.positions() == recomputed.positions());
  EXPECT_TRUE(cached.log_scales() == recomputed.log_scales());
  EXPECT_TRUE(cached.rotations() == recomputed.rotations());
  EXPECT_TRUE(cached.logit_opacities() == recomputed.logit_opacities());
  EXPECT_TRUE(cached.sh_coefficients() == recomputed.sh_coefficients());
  EXPECT_TRUE(cached.mean_pixels() == recomputed.mean_pixels());

  domain::frame::RenderedImage zero_alpha = weights;
  zero_alpha.alpha() =
      Eigen::MatrixXf::Zero(FiniteDifferenceSetup::kHeight_, FiniteDifferenceSetup::kWidth_);
  const domain::splat::GaussianSetGradients with_zero_alpha =
      *SplatBackwardRasterizerWithSorting::Run(gaussians, camera, settings, cache, zero_alpha);
  EXPECT_TRUE(with_zero_alpha.positions() == cached.positions());
}

TEST(SplatBackwardRasterizerWithSorting, RejectsMismatchedGradientImage) {
  const domain::frame::PinholeCamera camera =
      test_support::MakeCamera(FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
                               FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const domain::splat::GaussianSet gaussians = test_support::GenerateRandomScene(camera, 2, 0, 3u);
  const domain::frame::RenderedImage wrong_size = test_support::MakeRandomImage(
      FiniteDifferenceSetup::kWidth_ - 1, FiniteDifferenceSetup::kHeight_, true, 1u);
  EXPECT_EQ(SplatBackwardRasterizerWithSorting::Run(gaussians, camera, settings, wrong_size),
            nullptr);
  domain::splat::RasterizationCache cache;
  SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  const domain::splat::GaussianSet other = test_support::GenerateRandomScene(camera, 3, 0, 3u);
  EXPECT_EQ(SplatBackwardRasterizerWithSorting::Run(
                other, camera, settings, cache,
                test_support::MakeRandomImage(FiniteDifferenceSetup::kWidth_,
                                              FiniteDifferenceSetup::kHeight_, true, 1u)),
            nullptr);
}

TEST(SplatBackwardRasterizerWithSorting, GradientStepOnOpacityReducesL1Loss) {
  const domain::frame::PinholeCamera camera =
      test_support::MakeCamera(FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
                               FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(0);
  test_support::AppendGaussian(&gaussians, Eigen::Vector3f(0.1f, -0.05f, 3.0f), 0.3f, 0.8f,
                               Eigen::Vector3f(0.9f, 0.7f, 0.1f));
  const domain::frame::RenderedImage target =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings);

  gaussians.logit_opacities()(0) = std::log(0.3f / 0.7f);
  domain::splat::RasterizationCache cache;
  const domain::frame::RenderedImage rendered =
      *SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  const domain::frame::ImageLoss loss = *LossCalculatorWithL1::Run(rendered, target);
  const domain::splat::GaussianSetGradients gradients =
      *SplatBackwardRasterizerWithSorting::Run(gaussians, camera, settings, cache, loss.gradient());
  ASSERT_LT(gradients.logit_opacities()(0), 0.0f);

  constexpr float kLearningRate = 5.0f;
  domain::splat::GaussianSet stepped = gaussians;
  stepped.logit_opacities()(0) -= kLearningRate * gradients.logit_opacities()(0);
  const domain::frame::ImageLoss stepped_loss = *LossCalculatorWithL1::Run(
      *SplatForwardRasterizerWithSorting::Run(stepped, camera, settings), target);
  EXPECT_LT(stepped_loss.value(), loss.value());
  EXPECT_GT(stepped.logit_opacities()(0), gaussians.logit_opacities()(0));
}

static domain::frame::PinholeCamera PerturbPose(const domain::frame::PinholeCamera& camera,
                                                const Eigen::Matrix<double, 6, 1>& correction) {
  const Eigen::Vector3d rotation_vector = correction.tail<3>();
  const double angle = rotation_vector.norm();
  Eigen::Matrix3d increment = Eigen::Matrix3d::Identity();
  if (angle > 0.0) {
    increment = Eigen::AngleAxisd(angle, rotation_vector / angle).toRotationMatrix();
  }
  domain::frame::PinholeCamera perturbed = camera;
  perturbed.rotation_camera_from_world() =
      (increment * camera.rotation_camera_from_world().cast<double>()).cast<float>();
  perturbed.translation_camera_from_world() =
      (increment * camera.translation_camera_from_world().cast<double>() + correction.head<3>())
          .cast<float>();
  return perturbed;
}

static double PoseLoss(const domain::splat::GaussianSet& gaussians,
                       const domain::frame::PinholeCamera& camera,
                       const domain::splat::RenderSettings& settings,
                       const domain::frame::RenderedImage& weights,
                       const Eigen::Matrix<double, 6, 1>& correction) {
  return test_support::WeightedSum(
      *SplatForwardRasterizerWithSorting::Run(gaussians, PerturbPose(camera, correction), settings),
      weights);
}

static double PoseCentralDifference(const domain::splat::GaussianSet& gaussians,
                                    const domain::frame::PinholeCamera& camera,
                                    const domain::splat::RenderSettings& settings,
                                    const domain::frame::RenderedImage& weights, int component,
                                    double step) {
  Eigen::Matrix<double, 6, 1> correction = Eigen::Matrix<double, 6, 1>::Zero();
  correction(component) = step;
  const double plus_loss = PoseLoss(gaussians, camera, settings, weights, correction);
  correction(component) = -step;
  const double minus_loss = PoseLoss(gaussians, camera, settings, weights, correction);
  return (plus_loss - minus_loss) / (2.0 * step);
}

static FiniteDifferenceSummary CheckPoseGradient(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& default_settings, const std::string& label) {
  domain::splat::RenderSettings settings = default_settings;
  settings.set_min_alpha(0.0f);
  domain::frame::RenderedImage weights =
      test_support::MakeRandomImage(camera.width(), camera.height(), true, 1234u);
  const float normalization = 1.0f / static_cast<float>(camera.width() * camera.height());
  weights.red() *= normalization;
  weights.green() *= normalization;
  weights.blue() *= normalization;
  weights.alpha() *= normalization;
  const domain::splat::GaussianSetGradients gradients =
      *SplatBackwardRasterizerWithSorting::Run(gaussians, camera, settings, weights);
  constexpr int kMaxRefinements = 5;
  constexpr double kCentralConsistency = 0.1;
  const char* const kComponentNames[6] = {"t_x", "t_y", "t_z", "w_x", "w_y", "w_z"};
  FiniteDifferenceSummary summary;
  for (int component = 0; component < 6; ++component) {
    double step = FiniteDifferenceSetup::kStep_;
    double central = PoseCentralDifference(gaussians, camera, settings, weights, component, step);
    double numeric = central;
    int refinements = kMaxRefinements;
    for (int refinement = 0; refinement < kMaxRefinements; ++refinement) {
      step *= 0.5;
      const double half_central =
          PoseCentralDifference(gaussians, camera, settings, weights, component, step);
      const double central_gap = std::abs(central - half_central);
      const double central_magnitude = std::max(std::abs(central), std::abs(half_central));
      if (central_gap <=
          kCentralConsistency * central_magnitude + FiniteDifferenceSetup::kAbsoluteTolerance_) {
        refinements = refinement;
        break;
      }
      central = half_central;
      numeric = central;
    }
    const double analytic = gradients.camera_pose()(component);
    const double error = std::abs(analytic - numeric);
    const double magnitude = std::max(std::abs(analytic), std::abs(numeric));
    const bool passed = error <= FiniteDifferenceSetup::kRelativeTolerance_ * magnitude +
                                     FiniteDifferenceSetup::kAbsoluteTolerance_;
    ++summary.checked;
    summary.passed += passed ? 1 : 0;
    summary.refined += refinements > 0 ? 1 : 0;
    summary.worst_absolute_error = std::max(summary.worst_absolute_error, error);
    if (magnitude > FiniteDifferenceSetup::kAbsoluteTolerance_) {
      ++summary.nonzero;
      summary.worst_relative_error = std::max(summary.worst_relative_error, error / magnitude);
    }
    EXPECT_TRUE(passed) << label << " pose " << kComponentNames[component]
                        << " analytic=" << analytic << " numeric=" << numeric
                        << " refinements=" << refinements;
  }
  return summary;
}

TEST(SplatBackwardRasterizerWithSortingTest, MatchesCentralDifferencesOnCameraPose) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
      FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const domain::splat::GaussianSet gaussians = MakeFiniteDifferenceScene(camera);
  domain::splat::RasterizationCache cache;
  SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  for (const auto& splat : cache.projected_splats()) {
    ASSERT_TRUE(splat.is_visible());
  }

  const std::string label = std::string("pose ") + "mip";
  const FiniteDifferenceSummary summary = CheckPoseGradient(gaussians, camera, settings, label);
  PrintSummary(label, summary);
  EXPECT_EQ(summary.passed, summary.checked);
  EXPECT_EQ(summary.nonzero, 6);
}

TEST(SplatBackwardRasterizerWithSortingTest, MatchesCentralDifferencesOnPoseWhenClamped) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
      FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::MakeEmptySet(3);
  test_support::AppendOffFrustumGaussian(&gaussians, camera);
  domain::splat::RasterizationCache cache;
  SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache);
  ASSERT_TRUE(cache.projected_splats()[0].is_visible());

  const std::string label = std::string("pose clamped ") + "mip";
  const FiniteDifferenceSummary summary = CheckPoseGradient(gaussians, camera, settings, label);
  PrintSummary(label, summary);
  EXPECT_EQ(summary.passed, summary.checked);
  EXPECT_GE(summary.nonzero, 5);
}

TEST(SplatBackwardRasterizerWithSortingTest, MatchesCentralDifferencesOnPoseWithEarlyOut) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
      FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  domain::splat::GaussianSet gaussians = test_support::GenerateRandomScene(camera, 4, 2, 77u);
  for (const auto& depth : {1.6f, 1.9f}) {
    test_support::AppendGaussian(
        &gaussians,
        camera.rotation_camera_from_world().transpose() *
            (Eigen::Vector3f(0.03f, -0.02f, depth) - camera.translation_camera_from_world()),
        0.6f, 0.985f, Eigen::Vector3f(0.7f, 0.4f, 0.3f));
  }
  gaussians.log_scales()(4, 0) = std::log(0.4f);

  const std::string label = std::string("pose early-out ") + "mip";
  const FiniteDifferenceSummary summary = CheckPoseGradient(gaussians, camera, settings, label);
  PrintSummary(label, summary);
  EXPECT_EQ(summary.passed, summary.checked);
}

TEST(SplatBackwardRasterizerWithSortingTest, PoseTranslationGradientEqualsSummedPositionGradient) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
      FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const domain::splat::GaussianSet gaussians = MakeFiniteDifferenceScene(camera);
  const domain::frame::RenderedImage weights = test_support::MakeRandomImage(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_, true, 1234u);
  const domain::splat::GaussianSetGradients gradients =
      *SplatBackwardRasterizerWithSorting::Run(gaussians, camera, settings, weights);
  const Eigen::Vector3d summed_position_gradient =
      gradients.positions().cast<double>().colwise().sum().transpose();
  const Eigen::Vector3d expected =
      camera.rotation_camera_from_world().cast<double>() * summed_position_gradient;
  for (int axis = 0; axis < 3; ++axis) {
    EXPECT_NEAR(gradients.camera_pose()(axis), expected(axis), 1e-5 * expected.norm()) << axis;
  }
}

TEST(SplatBackwardRasterizerWithSorting, PoseGradientIgnoresCulledGaussians) {
  const domain::frame::PinholeCamera camera = test_support::MakeTiltedCamera(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_,
      FiniteDifferenceSetup::kFocalLength_);
  const domain::splat::RenderSettings settings = test_support::MakeSettings(camera);
  const domain::splat::GaussianSet visible = test_support::GenerateRandomScene(camera, 3, 1, 8u);
  domain::splat::GaussianSet with_culled = visible;
  test_support::AppendGaussian(
      &with_culled,
      camera.rotation_camera_from_world().transpose() *
          (Eigen::Vector3f(0.0f, 0.0f, -2.0f) - camera.translation_camera_from_world()),
      0.5f, 0.9f, Eigen::Vector3f(1.0f, 0.0f, 0.0f));
  const domain::frame::RenderedImage weights = test_support::MakeRandomImage(
      FiniteDifferenceSetup::kWidth_, FiniteDifferenceSetup::kHeight_, true, 9u);
  const domain::splat::GaussianSetGradients expected =
      *SplatBackwardRasterizerWithSorting::Run(visible, camera, settings, weights);
  const domain::splat::GaussianSetGradients actual =
      *SplatBackwardRasterizerWithSorting::Run(with_culled, camera, settings, weights);
  EXPECT_FALSE(expected.camera_pose().isZero(0.0f));
  EXPECT_TRUE(actual.camera_pose() == expected.camera_pose());
}

}  // namespace phase::core::geometry
