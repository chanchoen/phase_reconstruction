#ifndef CORE_GEOMETRY_STRUCTURE_FROM_MOTION_SIMILAR_IMAGE_CALCULATOR_WITH_VLAD_H_
#define CORE_GEOMETRY_STRUCTURE_FROM_MOTION_SIMILAR_IMAGE_CALCULATOR_WITH_VLAD_H_

#include <cstddef>
#include <vector>

#include "domain/sfm/image_features.h"
#include "wrapped_external/eigen_dense_include.h"

namespace phase::core::geometry {

class SimilarImageCalculatorWithVlad {
 public:
  static std::vector<std::vector<std::size_t>> Run(
      const std::vector<domain::sfm::ImageFeatures>& features,
      const std::vector<std::size_t>& query_images, std::size_t similar_image_count);

 private:
  using Matrix = Eigen::Matrix<float, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;

  static Matrix SampleDescriptors(const std::vector<domain::sfm::ImageFeatures>& features);
  static Matrix TrainCodebook(const Matrix& samples);
  static std::vector<Eigen::Index> CalculateNearestCodewords(const Matrix& descriptors,
                                                             const Matrix& codebook);
  static void AssignBlock(const Matrix& descriptors, const Matrix& codebook,
                          const Eigen::VectorXf& codeword_norms, Eigen::Index block,
                          std::vector<Eigen::Index>* nearest);
  static void WriteSimilarImages(const Matrix& image_vectors,
                                 const std::vector<std::size_t>& query_images,
                                 std::size_t similar_image_count, std::size_t query,
                                 std::vector<std::vector<std::size_t>>* similar_images);
  static Matrix CalculateImageVectors(const std::vector<domain::sfm::ImageFeatures>& features,
                                      const Matrix& codebook);
  static void WriteImageVector(const domain::sfm::ImageFeatures& features, const Matrix& codebook,
                               Eigen::Index image, Matrix* image_vectors);
  static std::vector<std::size_t> FindMostSimilarImages(const Matrix& image_vectors,
                                                        std::size_t query_image,
                                                        std::size_t similar_image_count);

  static constexpr Eigen::Index kCodebookSize_ = 64;
  static constexpr std::size_t kMaxSampleCount_ = 100000;
  static constexpr std::size_t kTrainingIterationCount_ = 10;
  static constexpr std::size_t kImagesPerTask_ = 4;
  static constexpr Eigen::Index kDescriptorsPerTask_ = 4096;
  static constexpr float kMinNorm_ = 1e-12f;
};

}  // namespace phase::core::geometry

#endif  // CORE_GEOMETRY_STRUCTURE_FROM_MOTION_SIMILAR_IMAGE_CALCULATOR_WITH_VLAD_H_
