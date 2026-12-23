#include "core/io/ply/ply_ascii_column_reader.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

namespace phase::core::io {

std::optional<PlyValueColumns> PlyAsciiColumnReader::Run(
    std::istream* stream, const std::vector<tinyply::PlyElement>& elements,
    const std::vector<PlyColumnRequest>& requests) {
  PlyValueColumns columns = CalculateEmptyColumns(requests);
  for (const tinyply::PlyElement& element : elements) {
    if (!ReadElement(element, stream, &columns)) {
      return std::nullopt;
    }
  }
  return columns;
}

PlyValueColumns PlyAsciiColumnReader::CalculateEmptyColumns(
    const std::vector<PlyColumnRequest>& requests) {
  PlyValueColumns columns;
  for (const PlyColumnRequest& request : requests) {
    columns[request.Key()];
  }
  return columns;
}

bool PlyAsciiColumnReader::ReadElement(const tinyply::PlyElement& element, std::istream* stream,
                                       PlyValueColumns* columns) {
  std::vector<std::vector<double>*> targets;
  for (const tinyply::PlyProperty& property : element.properties) {
    PlyColumnRequest request;
    request.set_element(element.name);
    request.set_property(property.name);
    const PlyValueColumns::iterator found = columns->find(request.Key());
    targets.push_back(found == columns->end() ? nullptr : &found->second);
  }
  for (std::size_t instance = 0; instance < element.size; ++instance) {
    for (std::size_t index = 0; index < element.properties.size(); ++index) {
      if (!ReadProperty(element.properties[index], stream, targets[index])) {
        return false;
      }
    }
  }
  return true;
}

bool PlyAsciiColumnReader::ReadProperty(const tinyply::PlyProperty& property, std::istream* stream,
                                        std::vector<double>* column) {
  std::size_t value_count = 1;
  if (property.isList) {
    const std::optional<double> count = ReadValue(stream);
    if (!count || *count < 0.0 || *count > kMaximumListCount_ || std::floor(*count) != *count) {
      return false;
    }
    value_count = static_cast<std::size_t>(*count);
    if (column != nullptr) {
      column->push_back(*count);
    }
  }
  for (std::size_t index = 0; index < value_count; ++index) {
    const std::optional<double> value = ReadValue(stream);
    if (!value) {
      return false;
    }
    if (column != nullptr) {
      column->push_back(*value);
    }
  }
  return true;
}

std::optional<double> PlyAsciiColumnReader::ReadValue(std::istream* stream) {
  std::string token;
  if (!(*stream >> token)) {
    return std::nullopt;
  }
  char* end = nullptr;
  const double value = std::strtod(token.c_str(), &end);
  if (end != token.c_str() + token.size()) {
    return std::nullopt;
  }
  return value;
}

std::string PlyColumnRequest::Key() const {
  return element_ + "." + property_;
}

const std::string& PlyColumnRequest::element() const {
  return element_;
}

void PlyColumnRequest::set_element(const std::string& element) {
  element_ = element;
}

const std::string& PlyColumnRequest::property() const {
  return property_;
}

void PlyColumnRequest::set_property(const std::string& property) {
  property_ = property;
}

}  // namespace phase::core::io
