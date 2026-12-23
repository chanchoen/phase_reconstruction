#include "domain/splat/gaussian_lod_hierarchy.h"

namespace phase::domain::splat {

bool GaussianLodNode::IsLeaf() const {
  return children_.empty();
}

const geometry::Bounds& GaussianLodNode::bounds() const {
  return bounds_;
}

geometry::Bounds& GaussianLodNode::bounds() {
  return bounds_;
}

void GaussianLodNode::set_bounds(const geometry::Bounds& bounds) {
  bounds_ = bounds;
}

int GaussianLodNode::parent() const {
  return parent_;
}

void GaussianLodNode::set_parent(int parent) {
  parent_ = parent;
}

const std::vector<int>& GaussianLodNode::children() const {
  return children_;
}

std::vector<int>& GaussianLodNode::children() {
  return children_;
}

void GaussianLodNode::set_children(const std::vector<int>& children) {
  children_ = children;
}

int GaussianLodNode::level() const {
  return level_;
}

void GaussianLodNode::set_level(int level) {
  level_ = level;
}

float GaussianLodNode::error() const {
  return error_;
}

void GaussianLodNode::set_error(float error) {
  error_ = error;
}

const std::vector<int>& GaussianLodPageSource::rows() const {
  return rows_;
}

std::vector<int>& GaussianLodPageSource::rows() {
  return rows_;
}

void GaussianLodPageSource::set_rows(const std::vector<int>& rows) {
  rows_ = rows;
}

const std::vector<int>& GaussianLodPageSource::merge_offsets() const {
  return merge_offsets_;
}

std::vector<int>& GaussianLodPageSource::merge_offsets() {
  return merge_offsets_;
}

void GaussianLodPageSource::set_merge_offsets(const std::vector<int>& merge_offsets) {
  merge_offsets_ = merge_offsets;
}

const std::vector<int>& GaussianLodPageSource::merge_members() const {
  return merge_members_;
}

std::vector<int>& GaussianLodPageSource::merge_members() {
  return merge_members_;
}

void GaussianLodPageSource::set_merge_members(const std::vector<int>& merge_members) {
  merge_members_ = merge_members;
}

bool GaussianLodHierarchy::is_grouped() const {
  return !node_groups_.empty();
}

bool GaussianLodHierarchy::is_skeleton() const {
  return !page_row_counts_.empty();
}

int GaussianLodHierarchy::PageRowCount(std::size_t node) const {
  return is_skeleton() ? page_row_counts_[node] : static_cast<int>(pages_[node].size());
}

bool GaussianLodHierarchy::IsValid() const {
  if (page_capacity_ <= 0 || nodes_.size() != pages_.size() ||
      (!page_sources_.empty() && page_sources_.size() != nodes_.size()) ||
      (!node_groups_.empty() && node_groups_.size() != nodes_.size()) ||
      (!page_row_counts_.empty() && page_row_counts_.size() != nodes_.size())) {
    return false;
  }
  for (std::size_t index = 0; index < nodes_.size(); ++index) {
    const GaussianLodNode& node = nodes_[index];
    if (!pages_[index].IsValid() || pages_[index].sh_degree() != sh_degree_ ||
        pages_[index].size() > page_capacity_ || !(node.error() >= 0.0f) ||
        (index == 0) != (node.parent() < 0) || node.parent() >= static_cast<int>(index)) {
      return false;
    }
    for (const int child : node.children()) {
      if (child <= static_cast<int>(index) || child >= static_cast<int>(nodes_.size()) ||
          nodes_[static_cast<std::size_t>(child)].parent() != static_cast<int>(index)) {
        return false;
      }
    }
  }
  return true;
}

const std::vector<GaussianLodNode>& GaussianLodHierarchy::nodes() const {
  return nodes_;
}

std::vector<GaussianLodNode>& GaussianLodHierarchy::nodes() {
  return nodes_;
}

void GaussianLodHierarchy::set_nodes(const std::vector<GaussianLodNode>& nodes) {
  nodes_ = nodes;
}

const std::vector<GaussianSet>& GaussianLodHierarchy::pages() const {
  return pages_;
}

std::vector<GaussianSet>& GaussianLodHierarchy::pages() {
  return pages_;
}

void GaussianLodHierarchy::set_pages(const std::vector<GaussianSet>& pages) {
  pages_ = pages;
}

int GaussianLodHierarchy::page_capacity() const {
  return page_capacity_;
}

void GaussianLodHierarchy::set_page_capacity(int page_capacity) {
  page_capacity_ = page_capacity;
}

int GaussianLodHierarchy::sh_degree() const {
  return sh_degree_;
}

void GaussianLodHierarchy::set_sh_degree(int sh_degree) {
  sh_degree_ = sh_degree;
}

const std::vector<GaussianLodPageSource>& GaussianLodHierarchy::page_sources() const {
  return page_sources_;
}

std::vector<GaussianLodPageSource>& GaussianLodHierarchy::page_sources() {
  return page_sources_;
}

void GaussianLodHierarchy::set_page_sources(
    const std::vector<GaussianLodPageSource>& page_sources) {
  page_sources_ = page_sources;
}

const std::vector<std::uint32_t>& GaussianLodHierarchy::node_groups() const {
  return node_groups_;
}

std::vector<std::uint32_t>& GaussianLodHierarchy::node_groups() {
  return node_groups_;
}

void GaussianLodHierarchy::set_node_groups(const std::vector<std::uint32_t>& node_groups) {
  node_groups_ = node_groups;
}

const std::vector<int>& GaussianLodHierarchy::page_row_counts() const {
  return page_row_counts_;
}

std::vector<int>& GaussianLodHierarchy::page_row_counts() {
  return page_row_counts_;
}

void GaussianLodHierarchy::set_page_row_counts(const std::vector<int>& page_row_counts) {
  page_row_counts_ = page_row_counts;
}

}  // namespace phase::domain::splat
