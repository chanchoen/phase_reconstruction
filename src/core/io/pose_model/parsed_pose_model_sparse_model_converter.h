#ifndef CORE_IO_POSE_MODEL_PARSED_POSE_MODEL_SPARSE_MODEL_CONVERTER_H_
#define CORE_IO_POSE_MODEL_PARSED_POSE_MODEL_SPARSE_MODEL_CONVERTER_H_

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "core/io/pose_model/parsed_pose_model.h"
#include "domain/frame/sparse_model.h"

namespace phase::core::io {

class ParsedPoseModelSparseModelConverter {
 public:
  static std::shared_ptr<domain::frame::SparseModel> Run(ParsedPoseModel* parsed);

 private:
  static bool MoveImages(ParsedPoseModel* parsed, domain::frame::SparseModel* model);
  static bool HasRepresentableTrackLengths(const std::vector<ParsedPoseModel::Point>& points);
  static std::optional<std::vector<std::uint32_t>> CalculateTrackImageIds(
      const std::vector<ParsedPoseModel::Point>& points);
  static void CopyPoints(const std::vector<ParsedPoseModel::Point>& points,
                         domain::frame::SparseModel* model);
  static bool HasFinitePoints(const domain::frame::SparseModel& model);
};

}  // namespace phase::core::io

#endif  // CORE_IO_POSE_MODEL_PARSED_POSE_MODEL_SPARSE_MODEL_CONVERTER_H_
