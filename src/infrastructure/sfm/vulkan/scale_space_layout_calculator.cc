#include "infrastructure/sfm/vulkan/scale_space_layout_calculator.h"

#include <algorithm>
#include <cmath>

namespace phase::infrastructure::sfm {

ScaleSpaceOctave::ScaleSpaceOctave(int octave, std::uint32_t width, std::uint32_t height)
    : octave_(octave), width_(width), height_(height) {}

std::size_t ScaleSpaceOctave::PixelCount() const {
  return static_cast<std::size_t>(width_) * height_;
}

float ScaleSpaceOctave::PixelStep() const {
  return std::ldexp(1.0f, octave_);
}

int ScaleSpaceOctave::octave() const {
  return octave_;
}

std::uint32_t ScaleSpaceOctave::width() const {
  return width_;
}

std::uint32_t ScaleSpaceOctave::height() const {
  return height_;
}

const std::vector<ScaleSpaceOctave>& ScaleSpaceLayout::octaves() const {
  return octaves_;
}

std::vector<ScaleSpaceOctave>& ScaleSpaceLayout::octaves() {
  return octaves_;
}

void ScaleSpaceLayout::set_octaves(const std::vector<ScaleSpaceOctave>& octaves) {
  octaves_ = octaves;
}

const std::vector<std::uint32_t>& ScaleSpaceLayout::blur_radii() const {
  return blur_radii_;
}

std::vector<std::uint32_t>& ScaleSpaceLayout::blur_radii() {
  return blur_radii_;
}

void ScaleSpaceLayout::set_blur_radii(const std::vector<std::uint32_t>& blur_radii) {
  blur_radii_ = blur_radii;
}

const std::vector<float>& ScaleSpaceLayout::blur_weights() const {
  return blur_weights_;
}

std::vector<float>& ScaleSpaceLayout::blur_weights() {
  return blur_weights_;
}

void ScaleSpaceLayout::set_blur_weights(const std::vector<float>& blur_weights) {
  blur_weights_ = blur_weights;
}

ScaleSpaceLayout ScaleSpaceLayoutCalculator::Run(std::uint32_t image_width,
                                                 std::uint32_t image_height) {
  ScaleSpaceLayout layout;
  if (image_width < kMinImageSize_ || image_height < kMinImageSize_) {
    return layout;
  }
  layout.octaves() = CalculateOctaves(image_width, image_height);
  const double upsampled_sigma = kNominalSigma_ * std::ldexp(1.0, -kFirstOctave_);
  AppendBlur(std::sqrt(LevelSigma(0) * LevelSigma(0) - upsampled_sigma * upsampled_sigma), &layout);
  for (std::uint32_t level = 1; level < kLevelCount_; ++level) {
    AppendBlur(std::sqrt(LevelSigma(level) * LevelSigma(level) -
                         LevelSigma(level - 1) * LevelSigma(level - 1)),
               &layout);
  }
  return layout;
}

float ScaleSpaceLayoutCalculator::CalculateSigma(float scale) {
  return static_cast<float>(
      kFirstLevelSigma_ *
      std::pow(2.0, (static_cast<double>(scale) - kFirstScale_) / kOctaveResolution_));
}

std::vector<ScaleSpaceOctave> ScaleSpaceLayoutCalculator::CalculateOctaves(
    std::uint32_t image_width, std::uint32_t image_height) {
  std::vector<ScaleSpaceOctave> octaves;
  std::uint32_t width = image_width << -kFirstOctave_;
  std::uint32_t height = image_height << -kFirstOctave_;
  for (std::size_t index = 0; index < kMaxOctaveCount_; ++index) {
    if (width < kMinOctaveSize_ || height < kMinOctaveSize_) {
      break;
    }
    octaves.emplace_back(kFirstOctave_ + static_cast<int>(index), width, height);
    width /= 2;
    height /= 2;
  }
  return octaves;
}

double ScaleSpaceLayoutCalculator::LevelSigma(std::uint32_t level) {
  return kFirstLevelSigma_ * std::pow(2.0, static_cast<double>(level) / kOctaveResolution_);
}

void ScaleSpaceLayoutCalculator::AppendBlur(double sigma, ScaleSpaceLayout* layout) {
  const std::uint32_t radius =
      std::min(kBlurWeightRowSize_ - 1,
               std::max<std::uint32_t>(
                   1, static_cast<std::uint32_t>(std::ceil(kBlurRadiusInSigmas_ * sigma))));
  std::vector<double> weights(kBlurWeightRowSize_, 0.0);
  double sum = 0.0;
  for (std::uint32_t tap = 0; tap <= radius; ++tap) {
    weights[tap] = std::exp(-0.5 * static_cast<double>(tap) * tap / (sigma * sigma));
    sum += tap == 0 ? weights[tap] : 2.0 * weights[tap];
  }
  for (const double weight : weights) {
    layout->blur_weights().push_back(static_cast<float>(weight / sum));
  }
  layout->blur_radii().push_back(radius);
}

}  // namespace phase::infrastructure::sfm
