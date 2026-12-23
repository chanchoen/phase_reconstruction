#include "domain/geometry/geometry_object_instance.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace phase::domain::geometry {

class GeometryObjectInstanceTestFixedRows final : public GeometryObjectInstance {
 public:
  GeometryObjectInstanceTestFixedRows() = default;
  explicit GeometryObjectInstanceTestFixedRows(std::shared_ptr<const std::vector<int>> rows)
      : GeometryObjectInstance(std::move(rows)) {}

  bool IsValid() const override { return true; }
};

TEST(GeometryObjectInstanceTest, RowsAreAscendingUniqueAndNotNegative) {
  EXPECT_TRUE(GeometryObjectInstance::IsAscendingUnique({}));
  EXPECT_TRUE(GeometryObjectInstance::IsAscendingUnique({0}));
  EXPECT_TRUE(GeometryObjectInstance::IsAscendingUnique({0, 2, 7}));
  EXPECT_FALSE(GeometryObjectInstance::IsAscendingUnique({2, 0})) << "not ascending";
  EXPECT_FALSE(GeometryObjectInstance::IsAscendingUnique({1, 1})) << "a row twice";
  EXPECT_FALSE(GeometryObjectInstance::IsAscendingUnique({-1, 3})) << "a negative row";
}

TEST(GeometryObjectInstanceTest, SizeIsTheRowCountAndZeroWithoutRows) {
  const GeometryObjectInstanceTestFixedRows without_rows;
  EXPECT_EQ(without_rows.size(), 0);
  EXPECT_EQ(without_rows.rows(), nullptr);
  const std::shared_ptr<const std::vector<int>> rows =
      std::make_shared<const std::vector<int>>(std::vector<int>{1, 3, 5});
  const GeometryObjectInstanceTestFixedRows with_rows(rows);
  EXPECT_EQ(with_rows.size(), 3);
  EXPECT_EQ(with_rows.rows(), rows);
}

TEST(GeometryObjectInstanceTest, RejectsRowsThatAreNotAscendingUnique) {
  const std::shared_ptr<const std::vector<int>> rows =
      std::make_shared<const std::vector<int>>(std::vector<int>{3, 1});
  EXPECT_THROW(GeometryObjectInstanceTestFixedRows{rows}, std::invalid_argument);
}

}  // namespace phase::domain::geometry
