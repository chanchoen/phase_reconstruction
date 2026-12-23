#include "core/geometry/structure_from_motion/similar_image_calculator_with_vlad.h"

#include <algorithm>
#include <cmath>
#include <numeric>

#include "wrapped_external/tbb_include.h"

namespace phase::core::geometry {

std::vector<std::vector<std::size_t>> SimilarImageCalculatorWithVlad::Run(
    const std::vector<domain::sfm::ImageFeatures>& features,
    const std::vector<std::size_t>& query_images, std::size_t similar_image_count) {
  std::vector<std::vector<std::size_t>> similar_images(query_images.size());
  const Matrix samples = SampleDescriptors(features);
  if (samples.rows() < kCodebookSize_ || similar_image_count == 0) {
    return similar_images;
  }
  const Matrix image_vectors = CalculateImageVectors(features, TrainCodebook(samples));
  tbb::parallel_for(
      std::size_t{0}, query_images.size(),
      [&image_vectors, &query_images, similar_image_count, &similar_images](std::size_t query) {
        WriteSimilarImages(image_vectors, query_images, similar_image_count, query,
                           &similar_images);
      });
  return similar_images;
}

void SimilarImageCalculatorWithVlad::WriteSimilarImages(
    const Matrix& image_vectors, const std::vector<std::size_t>& query_images,
    std::size_t similar_image_count, std::size_t query,
    std::vector<std::vector<std::size_t>>* similar_images) {
  if (query_images[query] < static_cast<std::size_t>(image_vectors.rows())) {
    (*similar_images)[query] =
        FindMostSimilarImages(image_vectors, query_images[query], similar_image_count);
  }
}

SimilarImageCalculatorWithVlad::Matrix SimilarImageCalculatorWithVlad::SampleDescriptors(
    const std::vector<domain::sfm::ImageFeatures>& features) {
  std::size_t descriptor_count = 0;
  for (const auto& image_features : features) {
    descriptor_count += image_features.FeatureCount();
  }
  const std::size_t step = std::max<std::size_t>(1, descriptor_count / kMaxSampleCount_);
  Matrix samples(static_cast<Eigen::Index>((descriptor_count + step - 1) / step),
                 domain::sfm::ImageFeatures::kDescriptorSize_);
  Eigen::Index sample = 0;
  std::size_t descriptor = 0;
  for (const auto& image_features : features) {
    const domain::sfm::ImageFeatures::Descriptors& descriptors = image_features.descriptors();
    for (Eigen::Index row = 0; row < descriptors.rows(); ++row, ++descriptor) {
      if (descriptor % step == 0) {
        samples.row(sample) = descriptors.row(row).cast<float>();
        ++sample;
      }
    }
  }
  return samples;
}

SimilarImageCalculatorWithVlad::Matrix SimilarImageCalculatorWithVlad::TrainCodebook(
    const Matrix& samples) {
  Matrix codebook(kCodebookSize_, samples.cols());
  for (Eigen::Index codeword = 0; codeword < kCodebookSize_; ++codeword) {
    codebook.row(codeword) = samples.row(codeword * samples.rows() / kCodebookSize_);
  }
  for (std::size_t iteration = 0; iteration < kTrainingIterationCount_; ++iteration) {
    const std::vector<Eigen::Index> nearest = CalculateNearestCodewords(samples, codebook);
    Matrix sums = Matrix::Zero(kCodebookSize_, samples.cols());
    std::vector<std::size_t> member_counts(static_cast<std::size_t>(kCodebookSize_), 0);
    for (Eigen::Index sample = 0; sample < samples.rows(); ++sample) {
      const Eigen::Index codeword = nearest[static_cast<std::size_t>(sample)];
      sums.row(codeword) += samples.row(sample);
      ++member_counts[static_cast<std::size_t>(codeword)];
    }
    for (Eigen::Index codeword = 0; codeword < kCodebookSize_; ++codeword) {
      const std::size_t member_count = member_counts[static_cast<std::size_t>(codeword)];
      if (member_count > 0) {
        codebook.row(codeword) = sums.row(codeword) / static_cast<float>(member_count);
      }
    }
  }
  return codebook;
}

std::vector<Eigen::Index> SimilarImageCalculatorWithVlad::CalculateNearestCodewords(
    const Matrix& descriptors, const Matrix& codebook) {
  const Eigen::VectorXf codeword_norms = codebook.rowwise().squaredNorm();
  std::vector<Eigen::Index> nearest(static_cast<std::size_t>(descriptors.rows()), 0);
  const Eigen::Index block_count =
      (descriptors.rows() + kDescriptorsPerTask_ - 1) / kDescriptorsPerTask_;
  tbb::parallel_for(Eigen::Index{0}, block_count,
                    [&descriptors, &codebook, &codeword_norms, &nearest](Eigen::Index block) {
                      AssignBlock(descriptors, codebook, codeword_norms, block, &nearest);
                    });
  return nearest;
}

void SimilarImageCalculatorWithVlad::AssignBlock(const Matrix& descriptors, const Matrix& codebook,
                                                 const Eigen::VectorXf& codeword_norms,
                                                 Eigen::Index block,
                                                 std::vector<Eigen::Index>* nearest) {
  const Eigen::Index first = block * kDescriptorsPerTask_;
  const Eigen::Index count = std::min(kDescriptorsPerTask_, descriptors.rows() - first);
  Matrix distances = -2.0f * descriptors.middleRows(first, count) * codebook.transpose();
  distances.rowwise() += codeword_norms.transpose();
  for (Eigen::Index row = 0; row < count; ++row) {
    distances.row(row).minCoeff(&(*nearest)[static_cast<std::size_t>(first + row)]);
  }
}

SimilarImageCalculatorWithVlad::Matrix SimilarImageCalculatorWithVlad::CalculateImageVectors(
    const std::vector<domain::sfm::ImageFeatures>& features, const Matrix& codebook) {
  Matrix image_vectors =
      Matrix::Zero(static_cast<Eigen::Index>(features.size()), kCodebookSize_ * codebook.cols());
  tbb::parallel_for(
      tbb::blocked_range<std::size_t>(0, features.size(), kImagesPerTask_),
      [&features, &codebook, &image_vectors](const tbb::blocked_range<std::size_t>& range) {
        for (std::size_t image = range.begin(); image < range.end(); ++image) {
          WriteImageVector(features[image], codebook, static_cast<Eigen::Index>(image),
                           &image_vectors);
        }
      });
  return image_vectors;
}

void SimilarImageCalculatorWithVlad::WriteImageVector(const domain::sfm::ImageFeatures& features,
                                                      const Matrix& codebook, Eigen::Index image,
                                                      Matrix* image_vectors) {
  if (features.FeatureCount() == 0) {
    return;
  }
  const Matrix descriptors = features.descriptors().cast<float>();
  const std::vector<Eigen::Index> nearest = CalculateNearestCodewords(descriptors, codebook);
  const Eigen::Index descriptor_size = codebook.cols();
  Matrix residuals = Matrix::Zero(kCodebookSize_, descriptor_size);
  for (Eigen::Index row = 0; row < descriptors.rows(); ++row) {
    const Eigen::Index codeword = nearest[static_cast<std::size_t>(row)];
    residuals.row(codeword) += descriptors.row(row) - codebook.row(codeword);
  }
  for (Eigen::Index codeword = 0; codeword < kCodebookSize_; ++codeword) {
    const float norm = residuals.row(codeword).norm();
    if (norm > kMinNorm_) {
      residuals.row(codeword) /= norm;
    }
  }
  Eigen::Map<Eigen::RowVectorXf> flat(residuals.data(), residuals.size());
  const float norm = flat.norm();
  if (norm > kMinNorm_) {
    image_vectors->row(image) = flat / norm;
  }
}

std::vector<std::size_t> SimilarImageCalculatorWithVlad::FindMostSimilarImages(
    const Matrix& image_vectors, std::size_t query_image, std::size_t similar_image_count) {
  const Eigen::VectorXf similarities =
      image_vectors * image_vectors.row(static_cast<Eigen::Index>(query_image)).transpose();
  std::vector<std::size_t> order(static_cast<std::size_t>(image_vectors.rows()));
  std::iota(order.begin(), order.end(), std::size_t{0});
  order.erase(order.begin() + static_cast<std::ptrdiff_t>(query_image));
  const std::size_t kept_count = std::min(similar_image_count, order.size());
  std::partial_sort(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(kept_count),
                    order.end(), [&similarities](std::size_t first, std::size_t second) {
                      const float first_similarity = similarities(static_cast<Eigen::Index>(first));
                      const float second_similarity =
                          similarities(static_cast<Eigen::Index>(second));
                      return first_similarity > second_similarity ||
                             (first_similarity == second_similarity && first < second);
                    });
  order.resize(kept_count);
  return order;
}

}  // namespace phase::core::geometry
