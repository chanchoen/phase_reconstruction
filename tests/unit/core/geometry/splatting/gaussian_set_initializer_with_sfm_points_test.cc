#include "core/geometry/splatting/gaussian_set_initializer_with_sfm_points.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

#include "core/io/pose_model/pinhole_camera_converter.h"
#include "domain/frame/pinhole_camera.h"
#include "domain/frame/rendered_image.h"
#include "domain/frame/sparse_model.h"
#include "domain/splat/gaussian_set.h"
#include "domain/splat/render_settings.h"
#include "test_support/cpu_reference/splat_forward_rasterizer_with_sorting.h"

namespace phase::core::geometry {

using ColorMatrix = Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3>;

static float ExpectedDc(std::uint8_t value) {
  constexpr double kShDc = 0.28209479177387814;
  return static_cast<float>((static_cast<double>(value) / 255.0 - 0.5) / kShDc);
}

static float ExpectedLogMean(double first, double second, double third) {
  return static_cast<float>(std::log((first + second + third) / 3.0));
}

static Eigen::MatrixXf AxisPoints() {
  Eigen::MatrixXf points(4, 3);
  points << 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f, 3.0f;
  return points;
}

static ColorMatrix AxisColors() {
  ColorMatrix colors(4, 3);
  colors << 0, 128, 255, 255, 255, 255, 1, 2, 3, 64, 127, 200;
  return colors;
}

static Eigen::MatrixXf IndexedPoints(Eigen::Index count) {
  Eigen::MatrixXf points(count, 3);
  for (Eigen::Index row = 0; row < count; ++row) {
    points.row(row) = Eigen::Vector3f(static_cast<float>(row), static_cast<float>(row % 7),
                                      static_cast<float>(row % 3))
                          .transpose();
  }
  return points;
}

TEST(GaussianSetInitializerWithSfmPoints, FieldsFollowThePaperInitialization) {
  constexpr double kShDc = 0.28209479177387814;
  const domain::splat::GaussianSet gaussians =
      *GaussianSetInitializerWithSfmPoints::Run(AxisPoints(), AxisColors(), Eigen::VectorXf(),
                                                SfmPointInitializationOptions())
           .gaussians();
  ASSERT_TRUE(gaussians.IsValid());
  ASSERT_EQ(gaussians.size(), 4);
  EXPECT_EQ(gaussians.sh_degree(), 3);
  EXPECT_EQ(gaussians.positions(), AxisPoints());

  const double sqrt5 = std::sqrt(5.0);
  const double sqrt10 = std::sqrt(10.0);
  const double sqrt13 = std::sqrt(13.0);
  const float expected_log_scales[4] = {
      ExpectedLogMean(1.0, 2.0, 3.0), ExpectedLogMean(1.0, sqrt5, sqrt10),
      ExpectedLogMean(2.0, sqrt5, sqrt13), ExpectedLogMean(3.0, sqrt10, sqrt13)};
  const float expected_logit =
      static_cast<float>(std::log(static_cast<double>(0.1f) / (1.0 - static_cast<double>(0.1f))));
  const ColorMatrix colors = AxisColors();
  const Eigen::MatrixXf& log_scales = gaussians.log_scales();
  const Eigen::MatrixXf& rotations = gaussians.rotations();
  const Eigen::VectorXf& logit_opacities = gaussians.logit_opacities();
  const Eigen::MatrixXf& sh_coefficients = gaussians.sh_coefficients();
  for (Eigen::Index row = 0; row < 4; ++row) {
    for (int axis = 0; axis < 3; ++axis) {
      EXPECT_NEAR(log_scales(row, axis), expected_log_scales[row], 1e-6f) << row;
    }
    EXPECT_EQ(rotations.row(row), Eigen::RowVector4f(1.0f, 0.0f, 0.0f, 0.0f));
    EXPECT_EQ(logit_opacities(row), expected_logit);
    for (int channel = 0; channel < 3; ++channel) {
      EXPECT_EQ(sh_coefficients(row, channel), ExpectedDc(colors(row, channel)));
    }
    EXPECT_TRUE((sh_coefficients.row(row).tail(45).array() == 0.0f).all());
  }
  EXPECT_NEAR(expected_logit, std::log(0.1 / 0.9), 1e-6);
  EXPECT_NEAR(ExpectedDc(255), 0.5 / kShDc, 1e-6);
}

TEST(GaussianSetInitializerWithSfmPoints, ShDegreeControlsCoefficientCount) {
  for (int degree = 0; degree <= 3; ++degree) {
    SfmPointInitializationOptions options;
    options.set_sh_degree(degree);
    const domain::splat::GaussianSet gaussians =
        *GaussianSetInitializerWithSfmPoints::Run(AxisPoints(), AxisColors(), Eigen::VectorXf(),
                                                  options)
             .gaussians();
    ASSERT_TRUE(gaussians.IsValid()) << degree;
    EXPECT_EQ(gaussians.sh_degree(), degree);
    const Eigen::Index columns = 3 * (degree + 1) * (degree + 1);
    ASSERT_EQ(gaussians.sh_coefficients().cols(), columns);
    EXPECT_EQ(gaussians.sh_coefficients()(2, 1), ExpectedDc(2));
    EXPECT_TRUE((gaussians.sh_coefficients().rightCols(columns - 3).array() == 0.0f).all());
  }
}

TEST(GaussianSetInitializerWithSfmPoints, ScalesAreClampedAndLonePointsUseTheFallback) {
  SfmPointInitializationOptions options;
  options.set_min_scale(2.5f);
  options.set_max_scale(2.6f);
  const domain::splat::GaussianSet clamped =
      *GaussianSetInitializerWithSfmPoints::Run(AxisPoints(), AxisColors(), Eigen::VectorXf(),
                                                options)
           .gaussians();
  EXPECT_EQ(clamped.log_scales()(0, 0), static_cast<float>(std::log(static_cast<double>(2.5f))));
  EXPECT_EQ(clamped.log_scales()(3, 2), static_cast<float>(std::log(static_cast<double>(2.6f))));

  const Eigen::MatrixXf duplicates = Eigen::MatrixXf::Constant(3, 3, 4.0f);
  const domain::splat::GaussianSet collapsed =
      *GaussianSetInitializerWithSfmPoints::Run(duplicates, ColorMatrix::Zero(3, 3),
                                                Eigen::VectorXf(), SfmPointInitializationOptions())
           .gaussians();
  EXPECT_TRUE(
      collapsed.log_scales().isConstant(static_cast<float>(std::log(static_cast<double>(1e-6f)))));

  SfmPointInitializationOptions lone_options;
  lone_options.set_isolated_point_scale(0.25f);
  const domain::splat::GaussianSet lone =
      *GaussianSetInitializerWithSfmPoints::Run(
           Eigen::MatrixXf::Ones(1, 3), ColorMatrix::Zero(1, 3), Eigen::VectorXf(), lone_options)
           .gaussians();
  ASSERT_TRUE(lone.IsValid());
  EXPECT_TRUE(lone.log_scales().isConstant(std::log(0.25f)));

  SfmPointInitializationOptions neighbor_options;
  neighbor_options.set_neighbor_count(1);
  const domain::splat::GaussianSet nearest =
      *GaussianSetInitializerWithSfmPoints::Run(AxisPoints(), AxisColors(), Eigen::VectorXf(),
                                                neighbor_options)
           .gaussians();
  EXPECT_EQ(nearest.log_scales()(3, 0), static_cast<float>(std::log(3.0)));
}

TEST(GaussianSetInitializerWithSfmPoints, SubsamplingIsDeterministicAndOrderPreserving) {
  const Eigen::MatrixXf points = IndexedPoints(1000);
  const ColorMatrix colors = ColorMatrix::Constant(1000, 3, 100);
  SfmPointInitializationOptions options;
  options.set_max_point_count(100);
  options.set_subsampling_seed(7);
  const domain::splat::GaussianSet first =
      *GaussianSetInitializerWithSfmPoints::Run(points, colors, Eigen::VectorXf(), options)
           .gaussians();
  const domain::splat::GaussianSet second =
      *GaussianSetInitializerWithSfmPoints::Run(points, colors, Eigen::VectorXf(), options)
           .gaussians();
  ASSERT_EQ(first.size(), 100);
  ASSERT_TRUE(first.IsValid());
  EXPECT_EQ(first.positions(), second.positions());
  EXPECT_EQ(first.log_scales(), second.log_scales());
  const Eigen::Index first_count = first.size();
  const Eigen::MatrixXf& first_positions = first.positions();
  for (Eigen::Index row = 1; row < first_count; ++row) {
    EXPECT_LT(first_positions(row - 1, 0), first_positions(row, 0));
  }
  for (Eigen::Index row = 0; row < first_count; ++row) {
    const Eigen::Index source = static_cast<Eigen::Index>(first_positions(row, 0));
    EXPECT_EQ(first_positions.row(row), points.row(source));
  }

  options.set_subsampling_seed(8);
  const domain::splat::GaussianSet reseeded =
      *GaussianSetInitializerWithSfmPoints::Run(points, colors, Eigen::VectorXf(), options)
           .gaussians();
  EXPECT_NE(first.positions(), reseeded.positions());

  options.set_max_point_count(1000);
  EXPECT_EQ(GaussianSetInitializerWithSfmPoints::Run(points, colors, Eigen::VectorXf(), options)
                .gaussians()
                ->size(),
            1000);
}

TEST(GaussianSetInitializerWithSfmPoints, ReprojectionErrorQuantileFiltersOutliers) {
  const Eigen::MatrixXf points = IndexedPoints(100);
  const ColorMatrix colors = ColorMatrix::Constant(100, 3, 30);
  Eigen::VectorXf errors(100);
  for (Eigen::Index row = 0; row < 100; ++row) {
    errors(row) = static_cast<float>((row * 37) % 100);
  }
  SfmPointInitializationOptions options;
  options.set_filter_by_reprojection_error(true);
  options.set_reprojection_error_quantile(0.9f);
  const domain::splat::GaussianSet filtered =
      *GaussianSetInitializerWithSfmPoints::Run(points, colors, errors, options).gaussians();
  ASSERT_EQ(filtered.size(), 90);
  const Eigen::Index filtered_count = filtered.size();
  const Eigen::MatrixXf& filtered_positions = filtered.positions();
  for (Eigen::Index row = 0; row < filtered_count; ++row) {
    const Eigen::Index source = static_cast<Eigen::Index>(filtered_positions(row, 0));
    EXPECT_LE(errors(source), 89.0f);
  }

  options.set_reprojection_error_quantile(1.0f);
  EXPECT_EQ(
      GaussianSetInitializerWithSfmPoints::Run(points, colors, errors, options).gaussians()->size(),
      100);

  options.set_filter_by_reprojection_error(false);
  options.set_reprojection_error_quantile(0.1f);
  EXPECT_EQ(
      GaussianSetInitializerWithSfmPoints::Run(points, colors, errors, options).gaussians()->size(),
      100);

  options.set_filter_by_reprojection_error(true);
  options.set_max_point_count(10);
  const domain::splat::GaussianSet both =
      *GaussianSetInitializerWithSfmPoints::Run(points, colors, errors, options).gaussians();
  ASSERT_EQ(both.size(), 10);
  const Eigen::Index both_count = both.size();
  const Eigen::MatrixXf& both_positions = both.positions();
  for (Eigen::Index row = 0; row < both_count; ++row) {
    EXPECT_LE(errors(static_cast<Eigen::Index>(both_positions(row, 0))), 9.0f);
  }
}

TEST(GaussianSetInitializerWithSfmPoints, TheErrorQuantileRankIsRoundedInDoublePrecision) {
  const Eigen::MatrixXf points = IndexedPoints(21);
  const ColorMatrix colors = ColorMatrix::Constant(21, 3, 30);
  Eigen::VectorXf errors(21);
  for (Eigen::Index row = 0; row < 21; ++row) {
    errors(row) = static_cast<float>(row);
  }
  SfmPointInitializationOptions options;
  options.set_filter_by_reprojection_error(true);
  options.set_reprojection_error_quantile(0.95f);
  EXPECT_EQ(
      GaussianSetInitializerWithSfmPoints::Run(points, colors, errors, options).gaussians()->size(),
      19)
      << "0.95f * 20 stays below 19 in double";
}

TEST(GaussianSetInitializerWithSfmPoints, EmptyInputYieldsEmptyValidSet) {
  SfmPointInitializationOptions options;
  options.set_sh_degree(1);
  const domain::splat::GaussianSet gaussians =
      *GaussianSetInitializerWithSfmPoints::Run(Eigen::MatrixXf(0, 3), ColorMatrix(0, 3),
                                                Eigen::VectorXf(), options)
           .gaussians();
  EXPECT_TRUE(gaussians.IsValid());
  EXPECT_EQ(gaussians.size(), 0);
  EXPECT_EQ(gaussians.sh_coefficients().cols(), 12);
}

TEST(GaussianSetInitializerWithSfmPoints, InvalidInputsAreRejected) {
  const Eigen::MatrixXf points = AxisPoints();
  const ColorMatrix colors = AxisColors();
  const Eigen::VectorXf no_errors;
  std::vector<SfmPointInitializationOptions> invalid_options(7);
  invalid_options[0].set_sh_degree(4);
  invalid_options[1].set_initial_opacity(1.0f);
  invalid_options[2].set_neighbor_count(0);
  invalid_options[3].set_min_scale(0.0f);
  invalid_options[4].set_max_scale(1e-7f);
  invalid_options[5].set_max_point_count(-1);
  invalid_options[6].set_filter_by_reprojection_error(true);
  const std::vector<SfmPointInitializationFailure> expected = {
      SfmPointInitializationFailure::kShDegree,
      SfmPointInitializationFailure::kInitialOpacity,
      SfmPointInitializationFailure::kNeighborCount,
      SfmPointInitializationFailure::kScales,
      SfmPointInitializationFailure::kScales,
      SfmPointInitializationFailure::kNegativeMaxPointCount,
      SfmPointInitializationFailure::kFilterErrors};
  for (std::size_t index = 0; index < invalid_options.size(); ++index) {
    const SfmPointInitialization rejected =
        GaussianSetInitializerWithSfmPoints::Run(points, colors, no_errors, invalid_options[index]);
    EXPECT_EQ(rejected.failure(), expected[index]) << index;
    EXPECT_EQ(rejected.gaussians(), nullptr) << index;
  }

  const SfmPointInitializationOptions defaults;
  EXPECT_EQ(GaussianSetInitializerWithSfmPoints::Run(points, ColorMatrix(3, 3), no_errors, defaults)
                .failure(),
            SfmPointInitializationFailure::kColorRows);
  EXPECT_EQ(GaussianSetInitializerWithSfmPoints::Run(Eigen::MatrixXf::Zero(4, 2), colors, no_errors,
                                                     defaults)
                .failure(),
            SfmPointInitializationFailure::kPointShape);
  Eigen::MatrixXf non_finite = points;
  non_finite(1, 1) = std::numeric_limits<float>::infinity();
  EXPECT_EQ(
      GaussianSetInitializerWithSfmPoints::Run(non_finite, colors, no_errors, defaults).failure(),
      SfmPointInitializationFailure::kNonFinitePoints);
  EXPECT_EQ(
      GaussianSetInitializerWithSfmPoints::Run(points, colors, Eigen::VectorXf::Zero(3), defaults)
          .failure(),
      SfmPointInitializationFailure::kReprojectionErrorRows);
}

TEST(GaussianSetInitializerWithSfmPoints, InitializedSetRendersThroughReferenceRasterizer) {
  domain::frame::SparseCamera sparse_camera;
  sparse_camera.set_camera_id(1);
  sparse_camera.set_model(domain::frame::SparseCameraModel::kPinhole);
  sparse_camera.set_width(48);
  sparse_camera.set_height(36);
  sparse_camera.set_params({40.0, 40.0, 24.0, 18.0});
  domain::frame::SparseImage sparse_image;
  sparse_image.set_image_id(1);
  sparse_image.set_camera_id(1);
  sparse_image.set_name("view.png");
  const std::optional<domain::frame::PinholeCamera> camera =
      io::PinholeCameraConverter::Run(sparse_camera, sparse_image);
  ASSERT_TRUE(camera.has_value());

  const int side = 8;
  Eigen::MatrixXf points(side * side, 3);
  ColorMatrix colors(side * side, 3);
  for (int y = 0; y < side; ++y) {
    for (int x = 0; x < side; ++x) {
      const Eigen::Index row = y * side + x;
      points.row(row) = Eigen::Vector3f(-0.7f + 0.2f * static_cast<float>(x),
                                        -0.7f + 0.2f * static_cast<float>(y), 3.0f)
                            .transpose();
      colors.row(row) << 230, 20, 20;
    }
  }
  const domain::splat::GaussianSet gaussians =
      *GaussianSetInitializerWithSfmPoints::Run(points, colors, Eigen::VectorXf(),
                                                SfmPointInitializationOptions())
           .gaussians();
  ASSERT_TRUE(gaussians.IsValid());
  EXPECT_NEAR(gaussians.log_scales()(3 * side + 3, 0), std::log(0.2f), 1e-5f);

  domain::splat::RenderSettings settings;
  settings.set_image_width(camera->width());
  settings.set_image_height(camera->height());
  settings.set_background_rgb(Eigen::Vector3f::Zero());
  domain::frame::RenderedImage image;
  ASSERT_NO_THROW(
      image = *geometry::SplatForwardRasterizerWithSorting::Run(gaussians, *camera, settings));
  ASSERT_EQ(image.red().rows(), 36);
  ASSERT_EQ(image.red().cols(), 48);
  EXPECT_TRUE(image.red().allFinite());
  EXPECT_TRUE(image.alpha().allFinite());
  EXPECT_GT(image.alpha()(18, 24), 0.2f);
  EXPECT_GT(image.red()(18, 24), image.green()(18, 24));
  EXPECT_GT(image.red()(18, 24), image.blue()(18, 24));
  EXPECT_EQ(image.alpha()(0, 0), 0.0f);
}

}  // namespace phase::core::geometry
