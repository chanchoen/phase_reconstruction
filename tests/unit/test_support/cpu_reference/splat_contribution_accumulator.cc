#include "test_support/cpu_reference/splat_contribution_accumulator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "core/geometry/splatting/rasterization_input_validator.h"
#include "test_support/cpu_reference/splat_pixel_alpha_calculator.h"
#include "test_support/cpu_reference/splat_pixel_list_calculator.h"
#include "test_support/cpu_reference/splat_projection_calculator_with_ewa.h"

namespace phase::core::geometry {

std::shared_ptr<domain::splat::SplatContributions> SplatContributionAccumulator::Run(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings, const LabelImage& label_image,
    const domain::splat::SplatContributionRowData& row_data) {
  if (!IsValidInput(gaussians, camera, settings, label_image, row_data)) {
    return nullptr;
  }
  const int width = settings.image_width();
  const int height = settings.image_height();
  const bool has_labels = label_image.size() > 0;
  const std::vector<domain::splat::ProjectedSplat> projected =
      SplatProjectionCalculatorWithEwa::Run(gaussians, camera, settings);
  const SplatPixelLists lists = SplatPixelListCalculator::Run(projected, width, height);
  const PixelInputs inputs{projected, lists, settings,
                           row_data,  width, settings.transmittance_epsilon()};
  domain::splat::SplatContributions result =
      CreateEmptyContributions(gaussians.size(), width, height, row_data);
  const PixelOutputs outputs{
      result.label_weights(),    result.total_weight(),   result.expected_depth(), result.alpha(),
      result.ray_median_depth(), result.dominant_label(), result.dominant_weight()};
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      AccumulatePixel(inputs, x, y, has_labels ? label_image(y, x) : 0u, outputs);
    }
  }
  return std::make_shared<domain::splat::SplatContributions>(std::move(result));
}

bool SplatContributionAccumulator::IsValidInput(
    const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings, const LabelImage& label_image,
    const domain::splat::SplatContributionRowData& row_data) {
  if (RasterizationInputValidator::Run(gaussians, camera, settings).has_value()) {
    return false;
  }
  if (row_data.HasRowLabels() && row_data.row_labels().size() != gaussians.size()) {
    return false;
  }
  if (row_data.HasRayFrames() && row_data.ray_frames().rows() != gaussians.size()) {
    return false;
  }
  return label_image.size() == 0 || (label_image.rows() == settings.image_height() &&
                                     label_image.cols() == settings.image_width());
}

domain::splat::SplatContributions SplatContributionAccumulator::CreateEmptyContributions(
    Eigen::Index gaussian_count, int width, int height,
    const domain::splat::SplatContributionRowData& row_data) {
  domain::splat::SplatContributions result;
  result.label_weights().resize(static_cast<std::size_t>(gaussian_count));
  result.total_weight() = Eigen::VectorXf::Zero(gaussian_count);
  result.expected_depth() = Eigen::MatrixXf::Zero(height, width);
  result.alpha() = Eigen::MatrixXf::Zero(height, width);
  if (row_data.HasRayFrames()) {
    result.ray_median_depth() = Eigen::MatrixXf::Zero(height, width);
  }
  if (row_data.HasRowLabels()) {
    result.dominant_label() = Eigen::MatrixXi::Zero(height, width);
    result.dominant_weight() = Eigen::MatrixXf::Zero(height, width);
  }
  return result;
}

void SplatContributionAccumulator::AccumulatePixel(const PixelInputs& inputs, int x, int y,
                                                   std::uint32_t label,
                                                   const PixelOutputs& outputs) {
  const std::size_t pixel = static_cast<std::size_t>(y) * inputs.width + x;
  const Eigen::Vector2f pixel_center(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f);
  float transmittance = 1.0f;
  float depth_sum = 0.0f;
  float ray_median_depth = 0.0f;
  const bool has_row_labels = inputs.row_data.HasRowLabels();
  std::vector<std::pair<int, float>> label_weights;
  const bool has_ray_frames = inputs.row_data.HasRayFrames();
  const Eigen::Vector4f& intrinsics = inputs.row_data.ray_intrinsics();
  const float ray_x = has_ray_frames ? (pixel_center.x() - intrinsics(2)) / intrinsics(0) : 0.0f;
  const float ray_y = has_ray_frames ? (pixel_center.y() - intrinsics(3)) / intrinsics(1) : 0.0f;
  for (int entry = inputs.lists.offsets[pixel]; entry < inputs.lists.offsets[pixel + 1]; ++entry) {
    const int splat_index = inputs.lists.splats[static_cast<std::size_t>(entry)];
    const domain::splat::ProjectedSplat& splat =
        inputs.projected[static_cast<std::size_t>(splat_index)];
    const SplatPixelAlpha pixel_alpha =
        SplatPixelAlphaCalculator::Run(splat, pixel_center, inputs.settings);
    if (!pixel_alpha.is_contributing) {
      continue;
    }
    const float weight = transmittance * pixel_alpha.alpha;
    outputs.label_weights[static_cast<std::size_t>(splat_index)][label] += weight;
    outputs.total_weight(splat_index) += weight;
    depth_sum += weight * splat.depth();
    const float next_transmittance = transmittance * (1.0f - pixel_alpha.alpha);
    if (has_row_labels) {
      const int row_label = inputs.row_data.row_labels()(splat_index);
      const auto found = std::find_if(
          label_weights.begin(), label_weights.end(),
          [row_label](const std::pair<int, float>& entry) { return entry.first == row_label; });
      if (found != label_weights.end()) {
        found->second += weight;
      } else if (label_weights.size() < kPixelLabelSlots_) {
        label_weights.emplace_back(row_label, weight);
      }
    }
    if (has_ray_frames) {
      if (transmittance >= kHalfTransmittance_ && next_transmittance < kHalfTransmittance_) {
        ray_median_depth =
            CalculateRayDepth(inputs.row_data.ray_frames().row(splat_index), ray_x, ray_y);
      }
    }
    transmittance = next_transmittance;
    if (transmittance < inputs.transmittance_epsilon) {
      break;
    }
  }
  const float alpha = 1.0f - transmittance;
  outputs.alpha(y, x) = alpha;
  outputs.expected_depth(y, x) = alpha > 0.0f ? depth_sum / alpha : 0.0f;
  if (has_ray_frames) {
    outputs.ray_median_depth(y, x) = ray_median_depth;
  }
  for (const std::pair<int, float>& entry : label_weights) {
    if (entry.second > outputs.dominant_weight(y, x)) {
      outputs.dominant_weight(y, x) = entry.second;
      outputs.dominant_label(y, x) = entry.first;
    }
  }
}

float SplatContributionAccumulator::CalculateRayDepth(const Eigen::Matrix<float, 1, 9>& frame,
                                                      float ray_x, float ray_y) {
  const float center_depth = frame(2);
  const float offset_x = frame(0) - center_depth * ray_x;
  const float offset_y = frame(1) - center_depth * ray_y;
  const float numerator = ray_x * (frame(3) * offset_x + frame(4) * offset_y) +
                          ray_y * (frame(4) * offset_x + frame(6) * offset_y) +
                          (frame(5) * offset_x + frame(7) * offset_y);
  const float denominator = frame(3) * ray_x * ray_x + 2.0f * frame(4) * ray_x * ray_y +
                            2.0f * frame(5) * ray_x + frame(6) * ray_y * ray_y +
                            2.0f * frame(7) * ray_y + frame(8);
  if (!(denominator > 0.0f) || !std::isfinite(numerator)) {
    return center_depth;
  }
  return std::clamp(center_depth + numerator / denominator, kMinDepthShare_ * center_depth,
                    kMaxDepthShare_ * center_depth);
}

}  // namespace phase::core::geometry
