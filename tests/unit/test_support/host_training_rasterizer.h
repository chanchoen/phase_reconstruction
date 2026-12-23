#ifndef TEST_UNIT_TEST_SUPPORT_HOST_TRAINING_RASTERIZER_H_
#define TEST_UNIT_TEST_SUPPORT_HOST_TRAINING_RASTERIZER_H_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "core/geometry/image/image_downsample_calculator_with_area_average.h"
#include "core/geometry/image/rendered_image_downsample_calculator_with_area_average.h"
#include "core/ports/reconstruction/gaussian_parameter_updater.h"
#include "core/ports/reconstruction/photometric_loss_calculator.h"
#include "core/ports/reconstruction/splat_rasterizer_backend.h"
#include "domain/frame/loss_weight_plane.h"
#include "domain/frame/photometric_loss.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/rgb_image.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/gaussian_set_gradients.h"
#include "domain/splat/render_settings.h"
#include "domain/splat/splat_contributions.h"
#include "test_support/cpu_reference/photometric_loss_calculator_with_cpu_reference.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"
#include "test_support/cpu_reference/splat_rasterizer_with_cpu_reference.h"
#include "test_support/host_gaussian_parameter_updater.h"

namespace phase::test_support {
class HostTrainingRasterizer : public core::ports::SplatRasterizerBackend {
 public:
  domain::splat::SplatRasterizerMemoryBudget memory_budget() const override { return {}; }
  core::ports::SplatRasterizerWorkload last_workload() const override { return {}; }
  void ReleaseCachedMemory() override {}
  std::optional<core::ports::SplatRasterizerForwardResult> ForwardGiven(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    return Forward(gaussians, camera, settings);
  }
  std::string backend_name() const override { return "host_training"; }

  std::shared_ptr<domain::splat::SplatContributions> Contributions(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data) override {
    return reference_.Contributions(gaussians, camera, settings, label_image, row_data);
  }

  std::optional<core::ports::SplatRasterizerForwardResult> Forward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    return reference_.Forward(Drawn(gaussians), camera, settings);
  }

  std::optional<core::ports::SplatRasterizerForwardResult> ForwardOnDevice(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings) override {
    std::optional<core::ports::SplatRasterizerForwardResult> result =
        Forward(gaussians, camera, settings);
    if (result.has_value()) {
      result->image() = domain::frame::RenderedImage();
    }
    return result;
  }

  virtual std::optional<domain::splat::GaussianSetGradients> Backward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const core::ports::SplatRasterizerCache> cache,
      const domain::frame::RenderedImage& image_gradient) {
    return reference_.Backward(Drawn(gaussians), camera, settings, std::move(cache),
                               image_gradient);
  }

  std::unique_ptr<core::ports::PhotometricLossCalculator> CreatePhotometricLossCalculator()
      override {
    return reference_.CreatePhotometricLossCalculator();
  }

  std::unique_ptr<core::ports::GaussianParameterUpdater> CreateGaussianParameterUpdater() override {
    return std::make_unique<HostGaussianParameterUpdater>();
  }

  bool BindResidentParameters(core::ports::GaussianParameterUpdater* updater) override {
    bound_ = updater;
    return true;
  }

  std::optional<core::ports::SplatRasterizerLossAndBackwardResult> LossAndBackward(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      std::shared_ptr<const core::ports::SplatRasterizerCache> cache,
      const domain::frame::RgbImage& codes,
      const domain::frame::LossWeightPlane& loss_weight) override {
    const std::shared_ptr<domain::frame::RenderedImage> rendered =
        core::geometry::SplatForwardRasterizerWithSorting::Run(Drawn(gaussians), camera, settings);
    if (rendered == nullptr) {
      return std::nullopt;
    }
    const std::optional<domain::frame::PhotometricLoss> loss =
        LossOfCodes(*rendered, codes, loss_weight);
    if (!loss.has_value()) {
      return std::nullopt;
    }
    core::ports::SplatRasterizerLossAndBackwardResult result;
    result.loss() = *loss;
    std::optional<domain::splat::GaussianSetGradients> gradients =
        Backward(gaussians, camera, settings, std::move(cache), result.loss().gradient());
    if (!gradients.has_value()) {
      return std::nullopt;
    }
    result.gradients() = std::move(*gradients);
    return result;
  }

  static std::optional<domain::frame::PhotometricLoss> LossOfCodes(
      const domain::frame::RenderedImage& rendered, const domain::frame::RgbImage& codes,
      const domain::frame::LossWeightPlane& loss_weight) {
    const int width = static_cast<int>(rendered.red().cols());
    const int height = static_cast<int>(rendered.red().rows());
    const std::optional<domain::frame::RenderedImage> target = TargetOfCodes(codes, width, height);
    if (!target.has_value()) {
      return std::nullopt;
    }
    if (loss_weight.size() == 0) {
      return infrastructure::rendering::PhotometricLossCalculatorWithCpuReference::Calculate(
          rendered, *target);
    }
    const std::optional<Eigen::MatrixXf> weight = WeightOfPlane(loss_weight, width, height);
    if (!weight.has_value()) {
      return std::nullopt;
    }
    return infrastructure::rendering::PhotometricLossCalculatorWithCpuReference::Calculate(
        rendered, *target, *weight);
  }

  static std::optional<domain::frame::RenderedImage> TargetOfCodes(
      const domain::frame::RgbImage& codes, int width, int height) {
    const int codes_width = codes.width();
    const int codes_height = codes.height();
    const std::vector<std::uint8_t>& pixels = codes.pixels();
    domain::frame::RenderedImage target;
    Eigen::MatrixXf& red = target.red();
    Eigen::MatrixXf& green = target.green();
    Eigen::MatrixXf& blue = target.blue();
    red.resize(codes_height, codes_width);
    green.resize(codes_height, codes_width);
    blue.resize(codes_height, codes_width);
    for (int y = 0; y < codes_height; ++y) {
      for (int x = 0; x < codes_width; ++x) {
        const std::size_t pixel = (static_cast<std::size_t>(y) * codes_width + x) *
                                  domain::frame::RgbImage::kChannelCount_;
        red(y, x) = pixels[pixel] / domain::frame::RgbImage::kMaxCodeValue_;
        green(y, x) = pixels[pixel + 1] / domain::frame::RgbImage::kMaxCodeValue_;
        blue(y, x) = pixels[pixel + 2] / domain::frame::RgbImage::kMaxCodeValue_;
      }
    }
    if (codes_width == width && codes_height == height) {
      return target;
    }
    const std::shared_ptr<domain::frame::RenderedImage> scaled =
        core::geometry::RenderedImageDownsampleCalculatorWithAreaAverage::Run(
            target, std::max(width, height));
    if (scaled == nullptr || scaled->red().cols() != width || scaled->red().rows() != height) {
      return std::nullopt;
    }
    return *scaled;
  }

  static std::optional<Eigen::MatrixXf> WeightOfPlane(
      const domain::frame::LossWeightPlane& loss_weight, int width, int height) {
    const Eigen::MatrixXf codes = loss_weight.cast<float>();
    if (loss_weight.cols() == width && loss_weight.rows() == height) {
      return Eigen::MatrixXf(codes / domain::frame::RgbImage::kMaxCodeValue_);
    }
    const std::shared_ptr<Eigen::MatrixXf> scaled =
        core::geometry::ImageDownsampleCalculatorWithAreaAverage::Run(codes,
                                                                      std::max(width, height));
    if (scaled == nullptr || scaled->cols() != width || scaled->rows() != height) {
      return std::nullopt;
    }
    return Eigen::MatrixXf(*scaled / domain::frame::RgbImage::kMaxCodeValue_);
  }

 private:
  const domain::splat::GaussianSet& Drawn(const domain::splat::GaussianSet& gaussians) {
    if (bound_ == nullptr) {
      return gaussians;
    }
    bound_->ReadParameters(&drawn_);
    return drawn_;
  }

  infrastructure::rendering::SplatRasterizerWithCpuReference reference_;
  core::ports::GaussianParameterUpdater* bound_ = nullptr;
  domain::splat::GaussianSet drawn_;
};

inline std::shared_ptr<HostTrainingRasterizer> MakeHostTrainingRasterizer() {
  return std::make_shared<HostTrainingRasterizer>();
}

}  // namespace phase::test_support

#endif  // TEST_UNIT_TEST_SUPPORT_HOST_TRAINING_RASTERIZER_H_
