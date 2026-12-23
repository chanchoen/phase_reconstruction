#ifndef TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_CONTRIBUTION_ACCUMULATOR_H_
#define TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_CONTRIBUTION_ACCUMULATOR_H_

#include <cstdint>
#include <map>
#include <memory>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/projected_splat.h"
#include "domain/splat/render_settings.h"
#include "domain/splat/splat_contribution_row_data.h"
#include "domain/splat/splat_contributions.h"
#include "test_support/cpu_reference/splat_pixel_list_calculator.h"

namespace phase::core::geometry {

class SplatContributionAccumulator {
 public:
  static std::shared_ptr<domain::splat::SplatContributions> Run(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data);

 private:
  static constexpr float kHalfTransmittance_ = 0.5f;
  static constexpr float kMinDepthShare_ = 0.5f;
  static constexpr float kMaxDepthShare_ = 2.0f;
  static constexpr std::size_t kPixelLabelSlots_ = 8;
  using LabelImage = Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>;

  struct PixelInputs {
    const std::vector<domain::splat::ProjectedSplat>& projected;
    const SplatPixelLists& lists;
    const domain::splat::RenderSettings& settings;
    const domain::splat::SplatContributionRowData& row_data;
    int width;
    float transmittance_epsilon;
  };

  struct PixelOutputs {
    std::vector<std::map<std::uint32_t, float>>& label_weights;
    Eigen::VectorXf& total_weight;
    Eigen::MatrixXf& expected_depth;
    Eigen::MatrixXf& alpha;
    Eigen::MatrixXf& ray_median_depth;
    Eigen::MatrixXi& dominant_label;
    Eigen::MatrixXf& dominant_weight;
  };

  static bool IsValidInput(const domain::splat::GaussianSet& gaussians,
                           const domain::frame::PinholeCamera& camera,
                           const domain::splat::RenderSettings& settings,
                           const LabelImage& label_image,
                           const domain::splat::SplatContributionRowData& row_data);
  static domain::splat::SplatContributions CreateEmptyContributions(
      Eigen::Index gaussian_count, int width, int height,
      const domain::splat::SplatContributionRowData& row_data);
  static void AccumulatePixel(const PixelInputs& inputs, int x, int y, std::uint32_t label,
                              const PixelOutputs& outputs);
  static float CalculateRayDepth(const Eigen::Matrix<float, 1, 9>& frame, float ray_x, float ray_y);
};

}  // namespace phase::core::geometry

#endif  // TEST_UNIT_TEST_SUPPORT_CPU_REFERENCE_SPLAT_CONTRIBUTION_ACCUMULATOR_H_
