#include "core/io/ply/ply_vertex_reader.h"

#include <cstring>
#include <exception>
#include <fstream>
#include <locale>
#include <sstream>
#include <system_error>
#include <utility>

#include "core/io/ply/ply_ascii_number_facet.h"
#include "wrapped_external/tinyply_include.h"

namespace phase::core::io {

std::optional<std::vector<PlyColumn>> PlyVertexReader::Run(
    const std::filesystem::path& path, const PlyHeader& header,
    const std::vector<std::string>& property_names) {
  std::error_code error;
  const std::uintmax_t file_size = std::filesystem::file_size(path, error);
  if (error || !IsReadable(header, property_names) || !AreCountsWithinFile(header, file_size)) {
    return std::nullopt;
  }
  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    return std::nullopt;
  }
  stream.imbue(std::locale(std::locale::classic(), new PlyAsciiNumberFacet()));
  stream.seekg(static_cast<std::streamoff>(header.data_offset()));
  if (!stream) {
    return std::nullopt;
  }

  std::vector<std::shared_ptr<tinyply::PlyData>> requested;
  try {
    tinyply::PlyFile file;
    std::istringstream header_text(TinyplyHeaderText(header));
    if (!file.parse_header(header_text)) {
      return std::nullopt;
    }
    requested.reserve(property_names.size());
    for (const auto& name : property_names) {
      requested.push_back(
          file.request_properties_from_element("vertex", {name}, kSinglePassListHint_));
    }
    file.read(stream);
  } catch (const std::exception&) {
    return std::nullopt;
  }
  if (stream.fail()) {
    return std::nullopt;
  }

  const PlyElement& vertex = *header.FindElement("vertex");
  std::vector<PlyColumn> columns;
  columns.reserve(requested.size());
  for (std::size_t index = 0; index < requested.size(); ++index) {
    const std::shared_ptr<tinyply::PlyData>& data = requested[index];
    PlyColumn column;
    column.set_type(vertex.FindProperty(property_names[index])->type());
    column.set_bytes(std::shared_ptr<const std::uint8_t>(data, data->buffer.get()));
    columns.push_back(std::move(column));
  }
  return columns;
}

double PlyVertexReader::Value(const PlyColumn& column, std::size_t row) {
  const PlyScalarType type = column.type();
  const std::uint8_t* source = column.bytes().get() + row * PlyHeaderReader::ScalarSize(type);
  switch (type) {
    case PlyScalarType::kInt8: {
      std::int8_t value = 0;
      std::memcpy(&value, source, sizeof(value));
      return static_cast<double>(value);
    }
    case PlyScalarType::kUint8: {
      std::uint8_t value = 0;
      std::memcpy(&value, source, sizeof(value));
      return static_cast<double>(value);
    }
    case PlyScalarType::kInt16: {
      std::int16_t value = 0;
      std::memcpy(&value, source, sizeof(value));
      return static_cast<double>(value);
    }
    case PlyScalarType::kUint16: {
      std::uint16_t value = 0;
      std::memcpy(&value, source, sizeof(value));
      return static_cast<double>(value);
    }
    case PlyScalarType::kInt32: {
      std::int32_t value = 0;
      std::memcpy(&value, source, sizeof(value));
      return static_cast<double>(value);
    }
    case PlyScalarType::kUint32: {
      std::uint32_t value = 0;
      std::memcpy(&value, source, sizeof(value));
      return static_cast<double>(value);
    }
    case PlyScalarType::kFloat32: {
      float value = 0.0f;
      std::memcpy(&value, source, sizeof(value));
      return static_cast<double>(value);
    }
    case PlyScalarType::kFloat64: {
      double value = 0.0;
      std::memcpy(&value, source, sizeof(value));
      return value;
    }
  }
  return 0.0;
}

bool PlyVertexReader::IsReadable(const PlyHeader& header,
                                 const std::vector<std::string>& property_names) {
  const PlyElement* vertex = header.FindElement("vertex");
  if (vertex == nullptr || property_names.empty()) {
    return false;
  }
  for (const auto& name : property_names) {
    const PlyProperty* property = vertex->FindProperty(name);
    if (property == nullptr || property->is_list()) {
      return false;
    }
  }
  for (const auto& element : header.elements()) {
    for (const auto& property : element.properties()) {
      if (property.is_list() && !IsInteger(property.count_type())) {
        return false;
      }
    }
    if (element.name() == "vertex") {
      return true;
    }
  }
  return true;
}

bool PlyVertexReader::AreCountsWithinFile(const PlyHeader& header, std::uint64_t file_size) {
  if (header.data_offset() > file_size) {
    return false;
  }
  std::uint64_t remaining = file_size - header.data_offset();
  for (const auto& element : header.elements()) {
    std::uint64_t min_record = 0;
    for (const auto& property : element.properties()) {
      min_record += header.format() == PlyFormat::kAscii
                        ? 1
                        : PlyHeaderReader::ScalarSize(property.is_list() ? property.count_type()
                                                                         : property.type());
    }
    if (element.count() > 0 && (min_record == 0 || element.count() > remaining / min_record)) {
      return false;
    }
    remaining -= element.count() * min_record;
    if (element.name() == "vertex") {
      return true;
    }
  }
  return true;
}

std::string PlyVertexReader::TinyplyHeaderText(const PlyHeader& header) {
  std::ostringstream text;
  text.imbue(std::locale::classic());
  text << "ply\nformat " << FormatName(header.format()) << " 1.0\n";
  for (const auto& element : header.elements()) {
    text << "element " << element.name() << " " << element.count() << "\n";
    for (const auto& property : element.properties()) {
      text << "property ";
      if (property.is_list()) {
        text << "list " << ScalarTypeName(property.count_type()) << " ";
      }
      text << ScalarTypeName(property.type()) << " " << property.name() << "\n";
    }
    if (element.name() == "vertex") {
      break;
    }
  }
  text << "end_header\n";
  return text.str();
}

const char* PlyVertexReader::FormatName(PlyFormat format) {
  switch (format) {
    case PlyFormat::kAscii:
      return "ascii";
    case PlyFormat::kBinaryLittleEndian:
      return "binary_little_endian";
    case PlyFormat::kBinaryBigEndian:
      return "binary_big_endian";
  }
  return "ascii";
}

const char* PlyVertexReader::ScalarTypeName(PlyScalarType type) {
  switch (type) {
    case PlyScalarType::kInt8:
      return "char";
    case PlyScalarType::kUint8:
      return "uchar";
    case PlyScalarType::kInt16:
      return "short";
    case PlyScalarType::kUint16:
      return "ushort";
    case PlyScalarType::kInt32:
      return "int";
    case PlyScalarType::kUint32:
      return "uint";
    case PlyScalarType::kFloat32:
      return "float";
    case PlyScalarType::kFloat64:
      return "double";
  }
  return "float";
}

bool PlyVertexReader::IsInteger(PlyScalarType type) {
  return type != PlyScalarType::kFloat32 && type != PlyScalarType::kFloat64;
}

PlyScalarType PlyColumn::type() const {
  return type_;
}

void PlyColumn::set_type(PlyScalarType type) {
  type_ = type;
}

const std::shared_ptr<const std::uint8_t>& PlyColumn::bytes() const {
  return bytes_;
}

void PlyColumn::set_bytes(std::shared_ptr<const std::uint8_t> bytes) {
  bytes_ = std::move(bytes);
}

}  // namespace phase::core::io
