#include "domain/splat/gaussian_labels.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace phase::domain::splat {

TEST(GaussianLabelsTest, StartsEmpty) {
  const GaussianLabels labels;
  EXPECT_EQ(labels.instance_ids().size(), 0);
  EXPECT_EQ(labels.confidence().size(), 0);
  EXPECT_TRUE(labels.class_names().empty());
  EXPECT_TRUE(labels.IsValidFor(0));
}

TEST(GaussianLabelsTest, KeepsTheFieldsItIsGiven) {
  const Eigen::VectorXi instance_ids = Eigen::VectorXi::Constant(2, 1);
  const Eigen::VectorXf confidence = Eigen::VectorXf::Constant(2, 0.5f);
  const std::vector<std::string> class_names = {"chair", "table"};
  GaussianLabels labels;
  labels.set_instance_ids(instance_ids);
  labels.set_confidence(confidence);
  labels.set_class_names(class_names);
  EXPECT_EQ(labels.instance_ids(), instance_ids);
  EXPECT_EQ(labels.confidence(), confidence);
  EXPECT_EQ(labels.class_names(), class_names);
  labels.class_names().push_back("lamp");
  labels.confidence()(0) = 0.25f;
  EXPECT_EQ(labels.class_names().size(), 3u);
  EXPECT_FLOAT_EQ(labels.confidence()(0), 0.25f);
}

TEST(GaussianLabelsTest, TheInstanceCountIsTheHighestId) {
  GaussianLabels labels;
  EXPECT_EQ(labels.InstanceCount(), 0);
  labels.instance_ids() = Eigen::VectorXi(4);
  labels.instance_ids() << 0, 3, 1, 0;
  EXPECT_EQ(labels.InstanceCount(), 3) << "ids need not be dense";
}

TEST(GaussianLabelsTest, LabelsFitAGaussianSetOfTheirLength) {
  GaussianLabels labels;
  labels.set_instance_ids(Eigen::VectorXi::Zero(3));
  labels.set_confidence(Eigen::VectorXf::Zero(3));
  EXPECT_TRUE(labels.IsValidFor(3));
  EXPECT_FALSE(labels.IsValidFor(4));
  labels.set_confidence(Eigen::VectorXf::Zero(2));
  EXPECT_FALSE(labels.IsValidFor(3));
}

}  // namespace phase::domain::splat
