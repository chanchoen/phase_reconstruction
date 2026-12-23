#ifndef APPS_LIBRARY_RECONSTRUCTED_GAUSSIAN_SPLATS_CONVERTER_H_
#define APPS_LIBRARY_RECONSTRUCTED_GAUSSIAN_SPLATS_CONVERTER_H_

#include <memory>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/splat/gaussian_set.h"
#include "phase/reconstructed_gaussian_splats.h"

namespace phase::apps::library {

class ReconstructedGaussianSplatsConverter {
 public:
  static std::shared_ptr<const ReconstructedGaussianSplats> Run(
      const domain::splat::GaussianSet& gaussians);

 private:
  static std::vector<float> CalculateRowValues(const Eigen::MatrixXf& matrix);
};

}  // namespace phase::apps::library

#endif  // APPS_LIBRARY_RECONSTRUCTED_GAUSSIAN_SPLATS_CONVERTER_H_
