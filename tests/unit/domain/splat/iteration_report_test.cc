#include "domain/splat/iteration_report.h"

#include <gtest/gtest.h>

namespace phase::domain::splat {

TEST(IterationReportTest, StartsAtZeroAndValid) {
  const IterationReport report;
  EXPECT_EQ(report.iteration(), 0);
  EXPECT_EQ(report.view_index(), 0);
  EXPECT_DOUBLE_EQ(report.l1_loss(), 0.0);
  EXPECT_DOUBLE_EQ(report.dssim_loss(), 0.0);
  EXPECT_DOUBLE_EQ(report.photometric_loss(), 0.0);
  EXPECT_DOUBLE_EQ(report.peak_signal_to_noise_ratio(), 0.0);
  EXPECT_EQ(report.gaussian_count(), 0);
  EXPECT_EQ(report.added_count(), 0);
  EXPECT_EQ(report.pruned_count(), 0);
  EXPECT_TRUE(report.IsValid());
}

TEST(IterationReportTest, KeepsTheFieldsItIsGiven) {
  IterationReport report;
  report.set_iteration(12);
  report.set_view_index(3);
  report.set_l1_loss(0.1);
  report.set_dssim_loss(0.2);
  report.set_photometric_loss(0.3);
  report.set_peak_signal_to_noise_ratio(25.0);
  report.set_gaussian_count(1000);
  report.set_added_count(10);
  report.set_pruned_count(5);
  EXPECT_EQ(report.iteration(), 12);
  EXPECT_EQ(report.view_index(), 3);
  EXPECT_DOUBLE_EQ(report.l1_loss(), 0.1);
  EXPECT_DOUBLE_EQ(report.dssim_loss(), 0.2);
  EXPECT_DOUBLE_EQ(report.photometric_loss(), 0.3);
  EXPECT_DOUBLE_EQ(report.peak_signal_to_noise_ratio(), 25.0);
  EXPECT_EQ(report.gaussian_count(), 1000);
  EXPECT_EQ(report.added_count(), 10);
  EXPECT_EQ(report.pruned_count(), 5);
  EXPECT_TRUE(report.IsValid());
}

TEST(IterationReportTest, ANegativeCountIsInvalid) {
  IterationReport report;
  report.set_iteration(-1);
  EXPECT_FALSE(report.IsValid());
  report = IterationReport();
  report.set_view_index(-1);
  EXPECT_FALSE(report.IsValid());
  report = IterationReport();
  report.set_gaussian_count(-1);
  EXPECT_FALSE(report.IsValid());
  report = IterationReport();
  report.set_added_count(-1);
  EXPECT_FALSE(report.IsValid());
  report = IterationReport();
  report.set_pruned_count(-1);
  EXPECT_FALSE(report.IsValid());
}

}  // namespace phase::domain::splat
