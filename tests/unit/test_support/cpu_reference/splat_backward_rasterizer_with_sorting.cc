#include "test_support/cpu_reference/splat_backward_rasterizer_with_sorting.h"

#include <optional>

#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"

namespace phase::core::geometry {

std::shared_ptr<domain::splat::GaussianSetGradients> SplatBackwardRasterizerWithSorting::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings,
    const domain::frame::RenderedImage& image_gradient) {
  domain::splat::RasterizationCache cache;
  if (SplatForwardRasterizerWithSorting::Run(gaussians, camera, settings, &cache) == nullptr) {
    return nullptr;
  }
  return Run(gaussians, camera, settings, cache, image_gradient);
}

std::shared_ptr<domain::splat::GaussianSetGradients> SplatBackwardRasterizerWithSorting::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings, const domain::splat::RasterizationCache& cache,
    const domain::frame::RenderedImage& image_gradient) {
  if (!AreInputsValid(gaussians, settings, cache, image_gradient)) {
    return nullptr;
  }
  const std::vector<SplatScreenGradient> screen_gradients =
      CalculateScreenGradients(settings, cache, image_gradient);

  const Eigen::Index count = gaussians.size();
  std::shared_ptr<domain::splat::GaussianSetGradients> gradients =
      std::make_shared<domain::splat::GaussianSetGradients>();
  Eigen::MatrixXf& positions = gradients->positions();
  Eigen::MatrixXf& log_scales = gradients->log_scales();
  Eigen::MatrixXf& rotations = gradients->rotations();
  Eigen::VectorXf& logit_opacities = gradients->logit_opacities();
  Eigen::MatrixXf& sh_coefficients = gradients->sh_coefficients();
  Eigen::MatrixXf& mean_pixels = gradients->mean_pixels();
  positions = Eigen::MatrixXf::Zero(count, 3);
  log_scales = Eigen::MatrixXf::Zero(count, 3);
  rotations = Eigen::MatrixXf::Zero(count, 4);
  logit_opacities = Eigen::VectorXf::Zero(count);
  sh_coefficients = Eigen::MatrixXf::Zero(count, gaussians.sh_coefficients().cols());
  mean_pixels = Eigen::MatrixXf::Zero(count, 2);
  const std::vector<domain::splat::ProjectedSplat>& projected_splats = cache.projected_splats();
  Eigen::Matrix<double, 6, 1> camera_pose_sum = Eigen::Matrix<double, 6, 1>::Zero();
  for (Eigen::Index index = 0; index < count; ++index) {
    const std::size_t slot = static_cast<std::size_t>(index);
    const domain::splat::ProjectedSplat& splat = projected_splats[slot];
    if (!splat.is_visible()) {
      continue;
    }
    const SplatScreenGradient& screen_gradient = screen_gradients[slot];
    const std::optional<SplatParameterGradient> parameter_gradient =
        SplatProjectionGradientCalculatorWithEwa::Run(gaussians, index, camera, settings, splat,
                                                      screen_gradient);
    if (!parameter_gradient.has_value()) {
      return nullptr;
    }
    positions.row(index) = parameter_gradient->position.transpose();
    log_scales.row(index) = parameter_gradient->log_scale.transpose();
    rotations.row(index) = parameter_gradient->rotation.transpose();
    logit_opacities(index) = parameter_gradient->logit_opacity;
    sh_coefficients.row(index) = parameter_gradient->sh_coefficients;
    mean_pixels.row(index) = screen_gradient.mean_pixel.transpose();
    camera_pose_sum += parameter_gradient->camera_pose.cast<double>();
  }
  gradients->camera_pose() = camera_pose_sum.cast<float>();
  return gradients;
}

bool SplatBackwardRasterizerWithSorting::AreInputsValid(
    const domain::splat::GaussianSet& gaussians, const domain::splat::RenderSettings& settings,
    const domain::splat::RasterizationCache& cache,
    const domain::frame::RenderedImage& image_gradient) {
  const int width = settings.image_width();
  const int height = settings.image_height();
  const std::size_t pixel_count =
      static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  if (!gaussians.IsValid() || cache.image_width() != width || cache.image_height() != height ||
      cache.projected_splats().size() != static_cast<std::size_t>(gaussians.size()) ||
      cache.pixel_list_offsets().size() != pixel_count + 1 ||
      cache.processed_counts().size() != pixel_count) {
    return false;
  }
  const Eigen::MatrixXf& red = image_gradient.red();
  const Eigen::MatrixXf& green = image_gradient.green();
  const Eigen::MatrixXf& blue = image_gradient.blue();
  const Eigen::MatrixXf& alpha = image_gradient.alpha();
  const bool color_shapes_match = red.rows() == height && red.cols() == width &&
                                  green.rows() == height && green.cols() == width &&
                                  blue.rows() == height && blue.cols() == width;
  const bool alpha_shape_matches =
      alpha.size() == 0 || (alpha.rows() == height && alpha.cols() == width);
  return color_shapes_match && alpha_shape_matches;
}

std::vector<SplatScreenGradient> SplatBackwardRasterizerWithSorting::CalculateScreenGradients(
    const domain::splat::RenderSettings& settings, const domain::splat::RasterizationCache& cache,
    const domain::frame::RenderedImage& image_gradient) {
  const std::vector<domain::splat::ProjectedSplat>& projected_splats = cache.projected_splats();
  const std::vector<int>& pixel_list_offsets = cache.pixel_list_offsets();
  const std::vector<int>& processed_counts = cache.processed_counts();
  const std::vector<int>& pixel_list_splats = cache.pixel_list_splats();
  const Eigen::MatrixXf& red_gradient = image_gradient.red();
  const Eigen::MatrixXf& green_gradient = image_gradient.green();
  const Eigen::MatrixXf& blue_gradient = image_gradient.blue();
  const Eigen::MatrixXf& alpha_gradients = image_gradient.alpha();
  const Eigen::Vector3f& background = settings.background_rgb();
  std::vector<SplatScreenGradient> screen_gradients(projected_splats.size());
  std::vector<PixelContribution> contributions;
  const bool has_alpha_gradient = alpha_gradients.size() > 0;
  const int width = cache.image_width();
  const int height = cache.image_height();
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const std::size_t pixel = static_cast<std::size_t>(y) * width + x;
      const Eigen::Vector2f pixel_center(static_cast<float>(x) + 0.5f,
                                         static_cast<float>(y) + 0.5f);
      const int list_begin = pixel_list_offsets[pixel];
      const int list_end = list_begin + processed_counts[pixel];
      contributions.clear();
      float transmittance = 1.0f;
      Eigen::Vector3f through = Eigen::Vector3f::Zero();
      for (int entry = list_begin; entry < list_end; ++entry) {
        PixelContribution contribution;
        contribution.splat_index = pixel_list_splats[static_cast<std::size_t>(entry)];
        const domain::splat::ProjectedSplat& splat =
            projected_splats[static_cast<std::size_t>(contribution.splat_index)];
        contribution.pixel_alpha = SplatPixelAlphaCalculator::Run(splat, pixel_center, settings);
        if (!contribution.pixel_alpha.is_contributing) {
          continue;
        }
        contribution.transmittance = transmittance;
        const float weight = transmittance * contribution.pixel_alpha.alpha;
        const Eigen::Vector3f& splat_color = splat.color();
        const float weighted_red = weight * splat_color.x();
        const float weighted_green = weight * splat_color.y();
        const float weighted_blue = weight * splat_color.z();
        through = Eigen::Vector3f(through.x() + weighted_red, through.y() + weighted_green,
                                  through.z() + weighted_blue);
        contribution.through = through;
        contributions.push_back(contribution);
        transmittance *= 1.0f - contribution.pixel_alpha.alpha;
      }
      const Eigen::Vector3f color_gradient(red_gradient(y, x), green_gradient(y, x),
                                           blue_gradient(y, x));
      const float alpha_gradient = has_alpha_gradient ? alpha_gradients(y, x) : 0.0f;
      AccumulatePixel(background, projected_splats, contributions, color_gradient, alpha_gradient,
                      through, transmittance, &screen_gradients);
    }
  }
  return screen_gradients;
}

void SplatBackwardRasterizerWithSorting::AccumulatePixel(
    const Eigen::Vector3f& background,
    const std::vector<domain::splat::ProjectedSplat>& projected_splats,
    const std::vector<PixelContribution>& contributions, const Eigen::Vector3f& color_gradient,
    float alpha_gradient, const Eigen::Vector3f& final_color, float final_transmittance,
    std::vector<SplatScreenGradient>* screen_gradients) {
  const float background_red = color_gradient.x() * background.x();
  const float background_green = color_gradient.y() * background.y();
  const float background_blue = color_gradient.z() * background.z();
  const float background_dot = background_red + background_green + background_blue - alpha_gradient;
  for (const PixelContribution& contribution : contributions) {
    const domain::splat::ProjectedSplat& splat =
        projected_splats[static_cast<std::size_t>(contribution.splat_index)];
    SplatScreenGradient& gradient =
        (*screen_gradients)[static_cast<std::size_t>(contribution.splat_index)];
    const SplatPixelAlpha& pixel_alpha = contribution.pixel_alpha;
    const float alpha = pixel_alpha.alpha;
    const float transmittance = contribution.transmittance;

    gradient.color += (transmittance * alpha) * color_gradient;
    if (pixel_alpha.is_clamped) {
      continue;
    }
    const Eigen::Vector3f& through = contribution.through;
    const Eigen::Vector3f& splat_color = splat.color();
    const float own_red = color_gradient.x() * splat_color.x();
    const float own_green = color_gradient.y() * splat_color.y();
    const float own_blue = color_gradient.z() * splat_color.z();
    const float own_dot = own_red + own_green + own_blue;
    const float residual_red = color_gradient.x() * (final_color.x() - through.x());
    const float residual_green = color_gradient.y() * (final_color.y() - through.y());
    const float residual_blue = color_gradient.z() * (final_color.z() - through.z());
    const float residual_dot = residual_red + residual_green + residual_blue;
    const float behind_transmittance = final_transmittance * background_dot;
    const float behind = residual_dot + behind_transmittance;
    const float own = transmittance * own_dot;
    const float alpha_value_gradient = own - behind / (1.0f - alpha);

    gradient.opacity += alpha_value_gradient * pixel_alpha.falloff;
    const float exponent_gradient = -0.5f * alpha_value_gradient * alpha;
    const Eigen::Vector3f& conic = splat.conic();
    const float dx = pixel_alpha.offset.x();
    const float dy = pixel_alpha.offset.y();
    gradient.conic += exponent_gradient * Eigen::Vector3f(dx * dx, 2.0f * dx * dy, dy * dy);
    gradient.mean_pixel -=
        2.0f * exponent_gradient *
        Eigen::Vector2f(conic.x() * dx + conic.y() * dy, conic.y() * dx + conic.z() * dy);
  }
}

}  // namespace phase::core::geometry
