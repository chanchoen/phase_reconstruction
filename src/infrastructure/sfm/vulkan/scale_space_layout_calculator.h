#ifndef INFRASTRUCTURE_SFM_VULKAN_SCALE_SPACE_LAYOUT_CALCULATOR_H_
#define INFRASTRUCTURE_SFM_VULKAN_SCALE_SPACE_LAYOUT_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "infrastructure/sfm/shaders/common/image_feature_contract.h"

namespace phase::infrastructure::sfm {

class ScaleSpaceOctave {
 public:
  ScaleSpaceOctave() = default;
  ScaleSpaceOctave(int octave, std::uint32_t width, std::uint32_t height);
  std::size_t PixelCount() const;
  float PixelStep() const;
  int octave() const;
  std::uint32_t width() const;
  std::uint32_t height() const;

 private:
  int octave_ = 0;
  std::uint32_t width_ = 0;
  std::uint32_t height_ = 0;
};

class ScaleSpaceLayout {
 public:
  const std::vector<ScaleSpaceOctave>& octaves() const;
  std::vector<ScaleSpaceOctave>& octaves();
  void set_octaves(const std::vector<ScaleSpaceOctave>& octaves);
  const std::vector<std::uint32_t>& blur_radii() const;
  std::vector<std::uint32_t>& blur_radii();
  void set_blur_radii(const std::vector<std::uint32_t>& blur_radii);
  const std::vector<float>& blur_weights() const;
  std::vector<float>& blur_weights();
  void set_blur_weights(const std::vector<float>& blur_weights);

 private:
  std::vector<ScaleSpaceOctave> octaves_;
  std::vector<std::uint32_t> blur_radii_;
  std::vector<float> blur_weights_;
};

class ScaleSpaceLayoutCalculator {
 public:
  static ScaleSpaceLayout Run(std::uint32_t image_width, std::uint32_t image_height);
  static float CalculateSigma(float scale);

  static constexpr int kFirstOctave_ = -1;
  static constexpr std::size_t kMaxOctaveCount_ = 4;
  static constexpr std::uint32_t kOctaveResolution_ = PHASE_SFM_OCTAVE_RESOLUTION;
  static constexpr std::uint32_t kLevelCount_ = PHASE_SFM_LEVEL_COUNT;
  static constexpr std::uint32_t kNextOctaveLevel_ = kOctaveResolution_;
  static constexpr std::uint32_t kDetectionLevelCount_ = kOctaveResolution_;
  static constexpr int kFirstScale_ = PHASE_SFM_FIRST_SCALE;
  static constexpr std::uint32_t kBlurWeightRowSize_ = PHASE_SFM_BLUR_WEIGHT_ROW_SIZE;
  static constexpr std::uint32_t kMinImageSize_ = 16;
  static constexpr double kFirstLevelSigma_ = 1.6;

 private:
  static std::vector<ScaleSpaceOctave> CalculateOctaves(std::uint32_t image_width,
                                                        std::uint32_t image_height);
  static double LevelSigma(std::uint32_t level);
  static void AppendBlur(double sigma, ScaleSpaceLayout* layout);

  static constexpr double kNominalSigma_ = 0.5;
  static constexpr double kBlurRadiusInSigmas_ = 4.0;
  static constexpr std::uint32_t kMinOctaveSize_ = 8;
};

}  // namespace phase::infrastructure::sfm

#endif  // INFRASTRUCTURE_SFM_VULKAN_SCALE_SPACE_LAYOUT_CALCULATOR_H_
