#ifndef PHASE_RECONSTRUCTED_POINT_CLOUD_H_
#define PHASE_RECONSTRUCTED_POINT_CLOUD_H_

#include <cstdint>
#include <vector>

namespace phase {

class ReconstructedPointCloud {
 public:
  ReconstructedPointCloud(std::vector<float> positions, std::vector<std::uint8_t> colors);

  const std::vector<float>& positions() const;
  const std::vector<std::uint8_t>& colors() const;

 private:
  std::vector<float> positions_;
  std::vector<std::uint8_t> colors_;
};

}  // namespace phase

#endif  // PHASE_RECONSTRUCTED_POINT_CLOUD_H_
