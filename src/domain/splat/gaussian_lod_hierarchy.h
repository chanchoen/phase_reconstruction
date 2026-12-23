#ifndef DOMAIN_SPLAT_GAUSSIAN_LOD_HIERARCHY_H_
#define DOMAIN_SPLAT_GAUSSIAN_LOD_HIERARCHY_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wrapped_external/eigen_dense_include.h"

#include "domain/geometry/bounds.h"
#include "domain/splat/gaussian_set.h"

namespace phase::domain::splat {

class GaussianLodNode {
 public:
  bool IsLeaf() const;

  const geometry::Bounds& bounds() const;
  geometry::Bounds& bounds();
  void set_bounds(const geometry::Bounds& bounds);
  int parent() const;
  void set_parent(int parent);
  const std::vector<int>& children() const;
  std::vector<int>& children();
  void set_children(const std::vector<int>& children);
  int level() const;
  void set_level(int level);
  float error() const;
  void set_error(float error);

 private:
  geometry::Bounds bounds_;
  int parent_ = -1;
  std::vector<int> children_;
  int level_ = 0;
  float error_ = 0.0f;
};

class GaussianLodPageSource {
 public:
  const std::vector<int>& rows() const;
  std::vector<int>& rows();
  void set_rows(const std::vector<int>& rows);
  const std::vector<int>& merge_offsets() const;
  std::vector<int>& merge_offsets();
  void set_merge_offsets(const std::vector<int>& merge_offsets);
  const std::vector<int>& merge_members() const;
  std::vector<int>& merge_members();
  void set_merge_members(const std::vector<int>& merge_members);

 private:
  std::vector<int> rows_;
  std::vector<int> merge_offsets_;
  std::vector<int> merge_members_;
};

class GaussianLodHierarchy {
 public:
  static constexpr std::uint32_t kNoGroup_ = 0xFFFFFFFFu;

  bool is_grouped() const;
  bool is_skeleton() const;
  int PageRowCount(std::size_t node) const;
  bool IsValid() const;

  const std::vector<GaussianLodNode>& nodes() const;
  std::vector<GaussianLodNode>& nodes();
  void set_nodes(const std::vector<GaussianLodNode>& nodes);
  const std::vector<GaussianSet>& pages() const;
  std::vector<GaussianSet>& pages();
  void set_pages(const std::vector<GaussianSet>& pages);
  int page_capacity() const;
  void set_page_capacity(int page_capacity);
  int sh_degree() const;
  void set_sh_degree(int sh_degree);
  const std::vector<GaussianLodPageSource>& page_sources() const;
  std::vector<GaussianLodPageSource>& page_sources();
  void set_page_sources(const std::vector<GaussianLodPageSource>& page_sources);
  const std::vector<std::uint32_t>& node_groups() const;
  std::vector<std::uint32_t>& node_groups();
  void set_node_groups(const std::vector<std::uint32_t>& node_groups);
  const std::vector<int>& page_row_counts() const;
  std::vector<int>& page_row_counts();
  void set_page_row_counts(const std::vector<int>& page_row_counts);

 private:
  std::vector<GaussianLodNode> nodes_;
  std::vector<GaussianSet> pages_;
  int page_capacity_ = 0;
  int sh_degree_ = 0;
  std::vector<GaussianLodPageSource> page_sources_;
  std::vector<std::uint32_t> node_groups_;
  std::vector<int> page_row_counts_;
};

}  // namespace phase::domain::splat

#endif  // DOMAIN_SPLAT_GAUSSIAN_LOD_HIERARCHY_H_
