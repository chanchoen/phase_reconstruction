#include "infrastructure/splat/preparation/splat_presentation_scene_generator.h"

#include <algorithm>
#include <stdexcept>
#include <thread>

namespace phase::infrastructure::splat {

SplatPresentationScene SplatPresentationSceneGenerator::Run(
    const domain::splat::GaussianSet& gaussians, int part_count) {
  if (!gaussians.IsValid()) {
    throw std::invalid_argument("Gaussian set has inconsistent field shapes.");
  }
  if (part_count < 1) {
    throw std::invalid_argument("The presentation scene needs at least one part.");
  }
  const int gaussian_count = static_cast<int>(gaussians.size());
  const int effective_part_count = std::min(part_count, std::max(gaussian_count, 1));
  const int base_size = gaussian_count / effective_part_count;
  const int remainder = gaussian_count % effective_part_count;

  SplatPresentationScene scene;
  scene.set_gaussian_count(gaussian_count);
  scene.parts().reserve(static_cast<std::size_t>(effective_part_count));
  scene.first_indices().reserve(static_cast<std::size_t>(effective_part_count));
  int first_index = 0;
  for (int part = 0; part < effective_part_count; ++part) {
    const int size = base_size + (part < remainder ? 1 : 0);
    domain::splat::GaussianSet slice;
    slice.set_sh_degree(gaussians.sh_degree());
    slice.positions() = gaussians.positions().middleRows(first_index, size);
    slice.log_scales() = gaussians.log_scales().middleRows(first_index, size);
    slice.rotations() = gaussians.rotations().middleRows(first_index, size);
    slice.logit_opacities() = gaussians.logit_opacities().segment(first_index, size);
    slice.sh_coefficients() = gaussians.sh_coefficients().middleRows(first_index, size);
    scene.parts().push_back(std::move(slice));
    scene.first_indices().push_back(first_index);
    first_index += size;
  }
  return scene;
}

const std::vector<domain::splat::GaussianSet>& SplatPresentationScene::parts() const {
  return parts_;
}

std::vector<domain::splat::GaussianSet>& SplatPresentationScene::parts() {
  return parts_;
}

void SplatPresentationScene::set_parts(const std::vector<domain::splat::GaussianSet>& parts) {
  parts_ = parts;
}

const std::vector<int>& SplatPresentationScene::first_indices() const {
  return first_indices_;
}

std::vector<int>& SplatPresentationScene::first_indices() {
  return first_indices_;
}

void SplatPresentationScene::set_first_indices(const std::vector<int>& first_indices) {
  first_indices_ = first_indices;
}

int SplatPresentationScene::gaussian_count() const {
  return gaussian_count_;
}

void SplatPresentationScene::set_gaussian_count(int gaussian_count) {
  gaussian_count_ = gaussian_count;
}

SplatPresentationScene SplatPresentationSceneGenerator::Run(
    const domain::splat::GaussianSet& gaussians) {
  const int hardware = static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
  return Run(gaussians, PartCount(static_cast<int>(gaussians.size()), hardware));
}

int SplatPresentationSceneGenerator::PartCount(int gaussian_count, int hardware_thread_count) {
  const int by_size = std::max(1, gaussian_count / kMinGaussiansPerPart_);
  return std::clamp(std::min(hardware_thread_count, by_size), 1, kMaxPartCount_);
}

}  // namespace phase::infrastructure::splat
