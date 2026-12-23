#ifndef CORE_PORTS_RECONSTRUCTION_SPLAT_CONTRIBUTION_RASTERIZER_H_
#define CORE_PORTS_RECONSTRUCTION_SPLAT_CONTRIBUTION_RASTERIZER_H_

#include <cstdint>
#include <memory>

#include "domain/frame/pinhole_camera.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "domain/splat/splat_contribution_row_data.h"
#include "domain/splat/splat_contributions.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::ports {

class SplatContributionRasterizer {
 public:
  virtual ~SplatContributionRasterizer() = default;

  virtual std::shared_ptr<domain::splat::SplatContributions> Contributions(
      const domain::splat::GaussianSet& gaussians, const domain::frame::PinholeCamera& camera,
      const domain::splat::RenderSettings& settings,
      const Eigen::Matrix<std::uint32_t, Eigen::Dynamic, Eigen::Dynamic>& label_image,
      const domain::splat::SplatContributionRowData& row_data) = 0;

 protected:
  SplatContributionRasterizer() = default;
  SplatContributionRasterizer(const SplatContributionRasterizer&) = default;
  SplatContributionRasterizer& operator=(const SplatContributionRasterizer&) = default;
};

}  // namespace phase::core::ports

#endif  // CORE_PORTS_RECONSTRUCTION_SPLAT_CONTRIBUTION_RASTERIZER_H_
