#include "domain/splat/gaussian_lod_hierarchy.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <vector>

namespace phase::domain::splat {

static GaussianSet PageOf(Eigen::Index count, int sh_degree) {
  GaussianSet page;
  page.set_sh_degree(sh_degree);
  page.positions() = Eigen::MatrixXf::Zero(count, 3);
  page.log_scales() = Eigen::MatrixXf::Zero(count, 3);
  page.rotations() = Eigen::MatrixXf::Zero(count, 4);
  page.logit_opacities() = Eigen::VectorXf::Zero(count);
  page.sh_coefficients() = Eigen::MatrixXf::Zero(count, GaussianSet::ShColumnCount(sh_degree));
  return page;
}

static GaussianLodHierarchy RootWithTwoLeaves() {
  GaussianLodHierarchy hierarchy;
  hierarchy.set_page_capacity(4);
  hierarchy.set_sh_degree(0);
  hierarchy.nodes().resize(3);
  hierarchy.nodes()[0].set_children({1, 2});
  hierarchy.nodes()[0].set_error(0.5f);
  hierarchy.nodes()[1].set_parent(0);
  hierarchy.nodes()[1].set_level(1);
  hierarchy.nodes()[2].set_parent(0);
  hierarchy.nodes()[2].set_level(1);
  hierarchy.set_pages({PageOf(2, 0), PageOf(4, 0), PageOf(3, 0)});
  return hierarchy;
}

TEST(GaussianLodNodeTest, StartsAsARootLeafWithoutError) {
  const GaussianLodNode node;
  EXPECT_TRUE(node.bounds().min().isZero());
  EXPECT_TRUE(node.bounds().max().isZero());
  EXPECT_EQ(node.parent(), -1);
  EXPECT_TRUE(node.children().empty());
  EXPECT_EQ(node.level(), 0);
  EXPECT_FLOAT_EQ(node.error(), 0.0f);
  EXPECT_TRUE(node.IsLeaf());
}

TEST(GaussianLodNodeTest, KeepsTheFieldsItIsGiven) {
  geometry::Bounds bounds;
  bounds.set_min(Eigen::Vector3f(-1.0f, -2.0f, -3.0f));
  bounds.set_max(Eigen::Vector3f(1.0f, 2.0f, 3.0f));
  GaussianLodNode node;
  node.set_bounds(bounds);
  node.set_parent(2);
  node.set_children({4, 5});
  node.set_level(3);
  node.set_error(0.75f);
  EXPECT_EQ(node.bounds().min(), bounds.min());
  EXPECT_EQ(node.bounds().max(), bounds.max());
  EXPECT_EQ(node.parent(), 2);
  EXPECT_EQ(node.children(), (std::vector<int>{4, 5}));
  EXPECT_EQ(node.level(), 3);
  EXPECT_FLOAT_EQ(node.error(), 0.75f);
  EXPECT_FALSE(node.IsLeaf());
  node.children().push_back(6);
  node.bounds().max().x() = 9.0f;
  EXPECT_EQ(node.children().size(), 3u);
  EXPECT_FLOAT_EQ(node.bounds().max().x(), 9.0f);
}

TEST(GaussianLodPageSourceTest, KeepsTheRowsAndMergeListsItIsGiven) {
  GaussianLodPageSource source;
  EXPECT_TRUE(source.rows().empty());
  EXPECT_TRUE(source.merge_offsets().empty());
  EXPECT_TRUE(source.merge_members().empty());
  source.set_rows({1, 2});
  source.set_merge_offsets({0, 2});
  source.set_merge_members({3, 4});
  EXPECT_EQ(source.rows(), (std::vector<int>{1, 2}));
  EXPECT_EQ(source.merge_offsets(), (std::vector<int>{0, 2}));
  EXPECT_EQ(source.merge_members(), (std::vector<int>{3, 4}));
  source.rows().push_back(7);
  source.merge_offsets().push_back(4);
  source.merge_members().push_back(8);
  EXPECT_EQ(source.rows().back(), 7);
  EXPECT_EQ(source.merge_offsets().back(), 4);
  EXPECT_EQ(source.merge_members().back(), 8);
}

TEST(GaussianLodHierarchyTest, StartsEmptyAndInvalidWithoutACapacity) {
  const GaussianLodHierarchy hierarchy;
  EXPECT_TRUE(hierarchy.nodes().empty());
  EXPECT_TRUE(hierarchy.pages().empty());
  EXPECT_EQ(hierarchy.page_capacity(), 0);
  EXPECT_EQ(hierarchy.sh_degree(), 0);
  EXPECT_TRUE(hierarchy.page_sources().empty());
  EXPECT_TRUE(hierarchy.node_groups().empty());
  EXPECT_TRUE(hierarchy.page_row_counts().empty());
  EXPECT_FALSE(hierarchy.IsValid());
}

TEST(GaussianLodHierarchyTest, KeepsTheFieldsItIsGiven) {
  GaussianLodPageSource source;
  source.set_rows({0});
  GaussianLodHierarchy hierarchy;
  hierarchy.set_nodes(std::vector<GaussianLodNode>(1));
  hierarchy.set_pages({PageOf(1, 1)});
  hierarchy.set_page_capacity(8);
  hierarchy.set_sh_degree(1);
  hierarchy.set_page_sources({source});
  hierarchy.set_node_groups({std::uint32_t{2}});
  hierarchy.set_page_row_counts({1});
  EXPECT_EQ(hierarchy.nodes().size(), 1u);
  EXPECT_EQ(hierarchy.pages().size(), 1u);
  EXPECT_EQ(hierarchy.page_capacity(), 8);
  EXPECT_EQ(hierarchy.sh_degree(), 1);
  ASSERT_EQ(hierarchy.page_sources().size(), 1u);
  EXPECT_EQ(hierarchy.page_sources()[0].rows(), (std::vector<int>{0}));
  EXPECT_EQ(hierarchy.node_groups(), (std::vector<std::uint32_t>{2u}));
  EXPECT_EQ(hierarchy.page_row_counts(), (std::vector<int>{1}));
  EXPECT_TRUE(hierarchy.IsValid());
}

TEST(GaussianLodHierarchyTest, ANodeWithoutChildrenIsALeaf) {
  const GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  EXPECT_FALSE(hierarchy.nodes()[0].IsLeaf());
  EXPECT_TRUE(hierarchy.nodes()[1].IsLeaf());
  EXPECT_TRUE(hierarchy.nodes()[2].IsLeaf());
}

TEST(GaussianLodHierarchyTest, ATreeWithAPagePerNodeWithinCapacityIsValid) {
  const GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  EXPECT_TRUE(hierarchy.IsValid());
  EXPECT_FALSE(hierarchy.is_grouped());
  EXPECT_FALSE(hierarchy.is_skeleton());
}

TEST(GaussianLodHierarchyTest, NeedsAPositiveCapacityAndAPagePerNode) {
  GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  hierarchy.set_page_capacity(0);
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy = RootWithTwoLeaves();
  hierarchy.pages().pop_back();
  EXPECT_FALSE(hierarchy.IsValid());
}

TEST(GaussianLodHierarchyTest, OptionalPerNodeListsMustMatchTheNodeCount) {
  GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  hierarchy.page_sources().resize(3);
  hierarchy.set_node_groups({0u, 1u, GaussianLodHierarchy::kNoGroup_});
  hierarchy.set_page_row_counts({2, 4, 3});
  EXPECT_TRUE(hierarchy.IsValid());
  hierarchy.page_sources().resize(2);
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy = RootWithTwoLeaves();
  hierarchy.set_node_groups({0u, 1u});
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy = RootWithTwoLeaves();
  hierarchy.set_page_row_counts({2, 4});
  EXPECT_FALSE(hierarchy.IsValid());
}

TEST(GaussianLodHierarchyTest, APageMustBeValidAtTheHierarchyDegreeAndWithinCapacity) {
  GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  hierarchy.pages()[1] = PageOf(5, 0);
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy = RootWithTwoLeaves();
  hierarchy.pages()[2] = PageOf(1, 1);
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy = RootWithTwoLeaves();
  hierarchy.pages()[2].logit_opacities() = Eigen::VectorXf::Zero(2);
  EXPECT_FALSE(hierarchy.IsValid());
}

TEST(GaussianLodHierarchyTest, ANodeErrorMustBeANonNegativeNumber) {
  GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  hierarchy.nodes()[1].set_error(-0.1f);
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy.nodes()[1].set_error(std::numeric_limits<float>::quiet_NaN());
  EXPECT_FALSE(hierarchy.IsValid());
}

TEST(GaussianLodHierarchyTest, OnlyTheFirstNodeIsARootAndParentsComeFirst) {
  GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  hierarchy.nodes()[0].set_parent(1);
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy = RootWithTwoLeaves();
  hierarchy.nodes()[2].set_parent(-1);
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy = RootWithTwoLeaves();
  hierarchy.nodes()[1].set_parent(2);
  hierarchy.nodes()[2].set_children({1});
  EXPECT_FALSE(hierarchy.IsValid());
}

TEST(GaussianLodHierarchyTest, AChildMustComeLaterAndPointBackAtItsParent) {
  GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  hierarchy.nodes()[0].set_children({1, 3});
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy = RootWithTwoLeaves();
  hierarchy.nodes()[1].set_children({1});
  EXPECT_FALSE(hierarchy.IsValid());
  hierarchy = RootWithTwoLeaves();
  hierarchy.nodes()[1].set_children({2});
  EXPECT_FALSE(hierarchy.IsValid()) << "node 2 names node 0 as its parent";
}

TEST(GaussianLodHierarchyTest, PageRowCountReadsTheSkeletonCountsOrThePageSize) {
  GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  EXPECT_EQ(hierarchy.PageRowCount(0), 2);
  EXPECT_EQ(hierarchy.PageRowCount(1), 4);
  hierarchy.set_page_row_counts({7, 8, 9});
  EXPECT_TRUE(hierarchy.is_skeleton());
  EXPECT_EQ(hierarchy.PageRowCount(0), 7);
  EXPECT_EQ(hierarchy.PageRowCount(2), 9);
}

TEST(GaussianLodHierarchyTest, NodeGroupsMarkAGroupedHierarchy) {
  GaussianLodHierarchy hierarchy = RootWithTwoLeaves();
  hierarchy.set_node_groups({GaussianLodHierarchy::kNoGroup_, 0u, 0u});
  EXPECT_TRUE(hierarchy.is_grouped());
  EXPECT_TRUE(hierarchy.IsValid());
}

}  // namespace phase::domain::splat
