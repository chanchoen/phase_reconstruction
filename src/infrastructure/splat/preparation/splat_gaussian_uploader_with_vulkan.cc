#include "infrastructure/splat/preparation/splat_gaussian_uploader_with_vulkan.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

#include "infrastructure/splat/preparation/rasterization_input_validator_with_exception.h"

namespace phase::infrastructure::splat {

void SplatGaussianUploaderWithVulkan::UploadParts(
    SplatPreparationResourcesWithVulkan& resources,
    const std::vector<const domain::splat::GaussianSet*>& parts,
    const std::vector<int>& first_indices) {
  const PartRows rows = CalculatePartRows(parts, first_indices);
  const std::size_t sh_columns = CalculateShColumnCount(rows.sh_degree);
  const std::size_t column_count = VulkanResidentGaussians::kGeometryColumns_ + sh_columns;
  if (rows.count > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max())) {
    throw std::invalid_argument("The Gaussian set is too large for the Vulkan splat preparation.");
  }
  ValidateColumnCapacity(column_count, rows.count);
  Release();
  vulkan::VulkanBuffer& destination = resources.Buffer(
      SplatPreparationResourcesWithVulkan::kGaussians, column_count * rows.count * sizeof(float));
  vulkan::VulkanComputeRecording recording(device_, resources.frames(), resources.uploads());
  for (std::size_t part = 0; part < parts.size(); ++part) {
    UploadPart(recording, destination, rows.count, *parts[part],
               static_cast<std::size_t>(first_indices[part]));
  }
  recording.SubmitAndWait();
  Remember(static_cast<int>(rows.count), rows.sh_degree, static_cast<int>(sh_columns));
}

SplatGaussianUploaderWithVulkan::PartRows SplatGaussianUploaderWithVulkan::CalculatePartRows(
    const std::vector<const domain::splat::GaussianSet*>& parts,
    const std::vector<int>& first_indices) {
  PartRows rows;
  for (std::size_t part = 0; part < parts.size(); ++part) {
    const domain::splat::GaussianSet& gaussians = *parts[part];
    if (!gaussians.IsValid() || (part > 0 && gaussians.sh_degree() != parts.front()->sh_degree()) ||
        static_cast<std::size_t>(first_indices[part]) != rows.count) {
      throw std::invalid_argument("Gaussian set has inconsistent field shapes.");
    }
    rows.sh_degree = gaussians.sh_degree();
    rows.count += static_cast<std::size_t>(gaussians.size());
  }
  return rows;
}

std::size_t SplatGaussianUploaderWithVulkan::CalculateShColumnCount(int sh_degree) {
  return static_cast<std::size_t>(domain::splat::GaussianSet::ShColumnCount(sh_degree));
}

void SplatGaussianUploaderWithVulkan::ValidateColumnCapacity(std::size_t column_count,
                                                             std::size_t count) {
  if (column_count * count > std::numeric_limits<std::uint32_t>::max()) {
    throw std::invalid_argument("The Gaussian set is too large for the Vulkan splat preparation.");
  }
}

void SplatGaussianUploaderWithVulkan::UploadPart(vulkan::VulkanComputeRecording& recording,
                                                 vulkan::VulkanBuffer& destination,
                                                 std::size_t count,
                                                 const domain::splat::GaussianSet& gaussians,
                                                 std::size_t first_row) {
  UploadGeometryColumns(recording, destination, count, gaussians, first_row);
  UploadColumns(recording, destination, count, gaussians.logit_opacities(),
                VulkanResidentGaussians::kLogitOpacityColumn_, first_row);
  UploadColumns(recording, destination, count, gaussians.sh_coefficients(),
                VulkanResidentGaussians::kGeometryColumns_, first_row);
}

void SplatGaussianUploaderWithVulkan::UploadGeometryColumns(
    vulkan::VulkanComputeRecording& recording, vulkan::VulkanBuffer& destination, std::size_t count,
    const domain::splat::GaussianSet& gaussians, std::size_t first_row) {
  UploadColumns(recording, destination, count, gaussians.positions(),
                VulkanResidentGaussians::kPositionColumn_, first_row);
  UploadColumns(recording, destination, count, gaussians.log_scales(),
                VulkanResidentGaussians::kLogScaleColumn_, first_row);
  UploadColumns(recording, destination, count, gaussians.rotations(),
                VulkanResidentGaussians::kRotationColumn_, first_row);
}

void SplatGaussianUploaderWithVulkan::UploadColumns(vulkan::VulkanComputeRecording& recording,
                                                    vulkan::VulkanBuffer& destination,
                                                    std::size_t count,
                                                    const Eigen::Ref<const Eigen::MatrixXf>& source,
                                                    std::size_t first_column,
                                                    std::size_t first_row) {
  const std::size_t rows = static_cast<std::size_t>(source.rows());
  if (rows == 0) {
    return;
  }
  for (Eigen::Index column = 0; column < source.cols(); ++column) {
    recording.Upload(
        destination, source.data() + static_cast<std::size_t>(column) * rows, rows * sizeof(float),
        ((first_column + static_cast<std::size_t>(column)) * count + first_row) * sizeof(float));
  }
}

void SplatGaussianUploaderWithVulkan::ValidateReservation(int row_count, int sh_degree) {
  if (row_count < 0 || sh_degree < 0 || sh_degree > kMaxShDegree_) {
    throw std::invalid_argument("The reserved Gaussian rows need a count and an SH degree 0-3.");
  }
}

void SplatGaussianUploaderWithVulkan::ReserveRows(SplatPreparationResourcesWithVulkan& resources,
                                                  int row_count, int sh_degree) {
  const std::size_t sh_columns = CalculateShColumnCount(sh_degree);
  const std::size_t column_count = VulkanResidentGaussians::kGeometryColumns_ + sh_columns;
  const std::size_t count = static_cast<std::size_t>(row_count);
  ValidateColumnCapacity(column_count, count);
  Release();
  const std::size_t bytes = std::max<std::size_t>(column_count * count, 1) * sizeof(float);
  vulkan::VulkanBuffer& destination =
      resources.Buffer(SplatPreparationResourcesWithVulkan::kGaussians, bytes);
  vulkan::VulkanComputeRecording recording(device_, resources.frames(), resources.uploads());
  recording.Fill(destination, kQuietNanBits_, bytes);
  recording.SubmitAndWait();
  Remember(row_count, sh_degree, static_cast<int>(sh_columns));
}

void SplatGaussianUploaderWithVulkan::ValidatePages(
    const std::vector<std::pair<int, const domain::splat::GaussianSet*>>& pages,
    int row_stride) const {
  for (const auto& [first_row, gaussians] : pages) {
    if (!has_gaussians_ || external_gaussians_ != nullptr || gaussians == nullptr ||
        !gaussians->IsValid() || gaussians->sh_degree() != sh_degree_ || first_row < 0 ||
        gaussians->size() > row_stride || first_row + row_stride > gaussian_count_) {
      throw std::invalid_argument("The page does not fit the reserved Gaussian rows.");
    }
  }
}

void SplatGaussianUploaderWithVulkan::UploadPages(
    SplatPreparationResourcesWithVulkan& resources,
    const std::vector<std::pair<int, const domain::splat::GaussianSet*>>& pages, int row_stride) {
  const std::size_t count = static_cast<std::size_t>(gaussian_count_);
  vulkan::VulkanBuffer& destination =
      resources.Buffer(SplatPreparationResourcesWithVulkan::kGaussians, gaussian_bytes());
  vulkan::VulkanComputeRecording recording(device_, resources.frames(), resources.uploads());
  std::vector<std::vector<float>> opacities;
  opacities.reserve(pages.size());
  for (const auto& [first_row, gaussians] : pages) {
    opacities.push_back(PageOpacities(*gaussians, row_stride));
    UploadPage(recording, destination, count, *gaussians, static_cast<std::size_t>(first_row),
               opacities.back());
  }
  recording.SubmitAndWait();
}

std::vector<float> SplatGaussianUploaderWithVulkan::PageOpacities(
    const domain::splat::GaussianSet& page, int row_stride) {
  std::vector<float> opacities(static_cast<std::size_t>(row_stride),
                               std::numeric_limits<float>::quiet_NaN());
  const Eigen::VectorXf& logit_opacities = page.logit_opacities();
  const Eigen::Index row_count = page.size();
  for (Eigen::Index row = 0; row < row_count; ++row) {
    opacities[static_cast<std::size_t>(row)] = logit_opacities(row);
  }
  return opacities;
}

void SplatGaussianUploaderWithVulkan::UploadPage(vulkan::VulkanComputeRecording& recording,
                                                 vulkan::VulkanBuffer& destination,
                                                 std::size_t count,
                                                 const domain::splat::GaussianSet& gaussians,
                                                 std::size_t first_row,
                                                 const std::vector<float>& opacities) {
  UploadGeometryColumns(recording, destination, count, gaussians, first_row);
  UploadColumns(recording, destination, count, gaussians.sh_coefficients(),
                VulkanResidentGaussians::kGeometryColumns_, first_row);
  recording.Upload(destination, opacities.data(), opacities.size() * sizeof(float),
                   CalculateOpacityOffset(count, first_row));
}

std::size_t SplatGaussianUploaderWithVulkan::CalculateOpacityOffset(std::size_t count,
                                                                    std::size_t first_row) {
  return (VulkanResidentGaussians::kLogitOpacityColumn_ * count + first_row) * sizeof(float);
}

void SplatGaussianUploaderWithVulkan::ValidateResident(const VulkanResidentGaussians& resident) {
  if (resident.parameters() == nullptr || !resident.parameters()->is_valid() ||
      resident.count() < 0 || resident.sh_degree() < 0 || resident.sh_degree() > kMaxShDegree_ ||
      resident.sh_column_count() !=
          domain::splat::GaussianSet::ShColumnCount(resident.sh_degree())) {
    throw std::invalid_argument("The resident Gaussians are not a valid set.");
  }
}

void SplatGaussianUploaderWithVulkan::UseResident(const VulkanResidentGaussians& resident) {
  Release();
  external_gaussians_ = resident.parameters();
  external_smoothing_ = resident.densify();
  Remember(resident.count(), resident.sh_degree(), resident.sh_column_count());
}

void SplatGaussianUploaderWithVulkan::ValidateFrame(
    const domain::frame::PinholeCamera& camera,
    const domain::splat::RenderSettings& settings) const {
  if (!has_gaussians_) {
    throw std::logic_error("Upload the Gaussians before preparing a frame.");
  }
  domain::splat::GaussianSet empty;
  empty.set_sh_degree(sh_degree_);
  empty.positions().resize(0, 3);
  empty.log_scales().resize(0, 3);
  empty.rotations().resize(0, domain::splat::GaussianSet::kRotationColumnCount_);
  empty.logit_opacities().resize(0);
  empty.sh_coefficients().resize(0, sh_column_count_);
  RasterizationInputValidatorWithException::Run(empty, camera, settings);
}

void SplatGaussianUploaderWithVulkan::Release() {
  has_gaussians_ = false;
  external_gaussians_ = nullptr;
  external_smoothing_ = nullptr;
}

void SplatGaussianUploaderWithVulkan::Remember(int count, int sh_degree, int sh_column_count) {
  gaussian_count_ = count;
  sh_degree_ = sh_degree;
  sh_column_count_ = sh_column_count;
  has_gaussians_ = true;
}

std::size_t SplatGaussianUploaderWithVulkan::gaussian_bytes() const {
  return (VulkanResidentGaussians::kGeometryColumns_ + static_cast<std::size_t>(sh_column_count_)) *
         static_cast<std::size_t>(gaussian_count_) * sizeof(float);
}

SplatGaussianUploaderWithVulkan::SplatGaussianUploaderWithVulkan(vulkan::VulkanDevice& device)
    : device_(device) {}

int SplatGaussianUploaderWithVulkan::gaussian_count() const {
  return gaussian_count_;
}

int SplatGaussianUploaderWithVulkan::sh_degree() const {
  return sh_degree_;
}

int SplatGaussianUploaderWithVulkan::sh_column_count() const {
  return sh_column_count_;
}

bool SplatGaussianUploaderWithVulkan::has_gaussians() const {
  return has_gaussians_;
}

const vulkan::VulkanBuffer* SplatGaussianUploaderWithVulkan::external_gaussians() const {
  return external_gaussians_;
}

const vulkan::VulkanBuffer* SplatGaussianUploaderWithVulkan::external_smoothing() const {
  return external_smoothing_;
}

}  // namespace phase::infrastructure::splat
