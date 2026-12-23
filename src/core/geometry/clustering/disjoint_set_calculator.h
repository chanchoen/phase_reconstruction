#ifndef CORE_GEOMETRY_CLUSTERING_DISJOINT_SET_CALCULATOR_H_
#define CORE_GEOMETRY_CLUSTERING_DISJOINT_SET_CALCULATOR_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class DisjointSets {
 public:
  const std::vector<std::uint32_t>& roots() const;
  std::vector<std::uint32_t>& roots();
  void set_roots(const std::vector<std::uint32_t>& roots);
  const std::vector<std::uint8_t>& is_joining() const;
  std::vector<std::uint8_t>& is_joining();
  void set_is_joining(const std::vector<std::uint8_t>& is_joining);

 private:
  std::vector<std::uint32_t> roots_;
  std::vector<std::uint8_t> is_joining_;
};

class DisjointSetCalculator {
 public:
  using Pairs = Eigen::Matrix<std::uint32_t, Eigen::Dynamic, 2>;

  static DisjointSets Run(std::size_t element_count, const Pairs& pairs);

 private:
  static std::uint32_t FindRootCompressingPath(std::uint32_t element,
                                               std::vector<std::uint32_t>* parents);
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_CLUSTERING_DISJOINT_SET_CALCULATOR_H_
