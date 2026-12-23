#ifndef CORE_IO_PLY_PLY_ASCII_COLUMN_READER_H_
#define CORE_IO_PLY_PLY_ASCII_COLUMN_READER_H_

#include <istream>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "wrapped_external/tinyply_include.h"

namespace phase::core::io {

class PlyColumnRequest {
 public:
  std::string Key() const;

  const std::string& element() const;
  void set_element(const std::string& element);
  const std::string& property() const;
  void set_property(const std::string& property);

 private:
  std::string element_;
  std::string property_;
};

using PlyValueColumns = std::map<std::string, std::vector<double>>;

class PlyAsciiColumnReader {
 public:
  static std::optional<PlyValueColumns> Run(std::istream* stream,
                                            const std::vector<tinyply::PlyElement>& elements,
                                            const std::vector<PlyColumnRequest>& requests);

 private:
  static PlyValueColumns CalculateEmptyColumns(const std::vector<PlyColumnRequest>& requests);
  static bool ReadElement(const tinyply::PlyElement& element, std::istream* stream,
                          PlyValueColumns* columns);
  static bool ReadProperty(const tinyply::PlyProperty& property, std::istream* stream,
                           std::vector<double>* column);
  static std::optional<double> ReadValue(std::istream* stream);

  static constexpr double kMaximumListCount_ = 1 << 16;
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_PLY_ASCII_COLUMN_READER_H_
