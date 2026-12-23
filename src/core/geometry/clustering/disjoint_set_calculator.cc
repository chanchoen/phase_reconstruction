#include "core/geometry/clustering/disjoint_set_calculator.h"

#include <algorithm>
#include <numeric>

namespace phase::core::geometry {

const std::vector<std::uint32_t>& DisjointSets::roots() const {
  return roots_;
}

std::vector<std::uint32_t>& DisjointSets::roots() {
  return roots_;
}

void DisjointSets::set_roots(const std::vector<std::uint32_t>& roots) {
  roots_ = roots;
}

const std::vector<std::uint8_t>& DisjointSets::is_joining() const {
  return is_joining_;
}

std::vector<std::uint8_t>& DisjointSets::is_joining() {
  return is_joining_;
}

void DisjointSets::set_is_joining(const std::vector<std::uint8_t>& is_joining) {
  is_joining_ = is_joining;
}

DisjointSets DisjointSetCalculator::Run(std::size_t element_count, const Pairs& pairs) {
  std::vector<std::uint32_t> parents(element_count);
  std::iota(parents.begin(), parents.end(), std::uint32_t{0});
  DisjointSets sets;
  sets.is_joining().assign(static_cast<std::size_t>(pairs.rows()), 0);
  for (Eigen::Index pair = 0; pair < pairs.rows(); ++pair) {
    const std::uint32_t first_root = FindRootCompressingPath(pairs(pair, 0), &parents);
    const std::uint32_t second_root = FindRootCompressingPath(pairs(pair, 1), &parents);
    if (first_root != second_root) {
      parents[std::max(first_root, second_root)] = std::min(first_root, second_root);
      sets.is_joining()[static_cast<std::size_t>(pair)] = 1;
    }
  }
  sets.roots().resize(element_count);
  for (std::size_t element = 0; element < element_count; ++element) {
    sets.roots()[element] = FindRootCompressingPath(static_cast<std::uint32_t>(element), &parents);
  }
  return sets;
}

std::uint32_t DisjointSetCalculator::FindRootCompressingPath(std::uint32_t element,
                                                             std::vector<std::uint32_t>* parents) {
  std::uint32_t root = element;
  while ((*parents)[root] != root) {
    root = (*parents)[root];
  }
  while ((*parents)[element] != root) {
    const std::uint32_t next = (*parents)[element];
    (*parents)[element] = root;
    element = next;
  }
  return root;
}

}  // namespace phase::core::geometry
