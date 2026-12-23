#include "core/io/ply/ply_header_reader.h"

#include <charconv>
#include <exception>
#include <fstream>
#include <sstream>
#include <system_error>
#include <utility>

#include "wrapped_external/tinyply_include.h"

namespace phase::core::io {

std::optional<PlyHeader> PlyHeaderReader::Run(const std::filesystem::path& path) {
  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    return std::nullopt;
  }
  std::string prefix(kMaxHeaderBytes_, '\0');
  stream.read(prefix.data(), static_cast<std::streamsize>(prefix.size()));
  prefix.resize(static_cast<std::size_t>(stream.gcount()));

  std::optional<PlyHeader> header = ReadFraming(prefix);
  if (!header) {
    return std::nullopt;
  }
  try {
    tinyply::PlyFile file;
    std::istringstream text(prefix.substr(0, header->data_offset()));
    if (!file.parse_header(text)) {
      return std::nullopt;
    }
    header->set_comments(file.get_comments());
    for (const tinyply::PlyElement& parsed_element : file.get_elements()) {
      if (parsed_element.name.empty() || header->FindElement(parsed_element.name) != nullptr) {
        return std::nullopt;
      }
      PlyElement element;
      element.set_name(parsed_element.name);
      element.set_count(static_cast<std::uint64_t>(parsed_element.size));
      std::vector<PlyProperty>& properties = element.properties();
      for (const tinyply::PlyProperty& parsed_property : parsed_element.properties) {
        const std::optional<PlyScalarType> type =
            ParseScalarType(tinyply::PropertyTable.at(parsed_property.propertyType).str);
        const std::optional<PlyScalarType> count_type =
            parsed_property.isList
                ? ParseScalarType(tinyply::PropertyTable.at(parsed_property.listType).str)
                : std::optional<PlyScalarType>(PlyScalarType::kUint8);
        if (!type || !count_type || parsed_property.name.empty() ||
            element.FindProperty(parsed_property.name) != nullptr) {
          return std::nullopt;
        }
        PlyProperty property;
        property.set_name(parsed_property.name);
        property.set_type(*type);
        property.set_is_list(parsed_property.isList);
        property.set_count_type(*count_type);
        properties.push_back(std::move(property));
      }
      if (element.count() > 0 && properties.empty()) {
        return std::nullopt;
      }
      header->elements().push_back(std::move(element));
    }
  } catch (const std::exception&) {
    return std::nullopt;
  }
  return header;
}

std::optional<PlyHeader> PlyHeaderReader::ReadFraming(std::string_view prefix) {
  PlyHeader header;
  bool format_seen = false;
  std::size_t line_begin = 0;
  for (int line_number = 0;; ++line_number) {
    const std::size_t line_end = prefix.find('\n', line_begin);
    if (line_end == std::string_view::npos) {
      return std::nullopt;
    }
    std::string_view line = prefix.substr(line_begin, line_end - line_begin);
    if (!line.empty() && line.back() == '\r') {
      line.remove_suffix(1);
    }
    line_begin = line_end + 1;

    const std::vector<std::string_view> tokens = Tokenize(line);
    if (line_number == 0) {
      if (tokens.size() != 1 || tokens[0] != "ply") {
        return std::nullopt;
      }
      continue;
    }
    if (tokens.empty() || tokens[0] == "comment" || tokens[0] == "obj_info") {
      continue;
    }
    if (tokens[0] == "end_header") {
      if (!format_seen || tokens.size() != 1) {
        return std::nullopt;
      }
      header.set_data_offset(line_begin);
      return header;
    }
    if (tokens[0] == "format") {
      const std::optional<PlyFormat> format = ParseFormat(tokens);
      if (format_seen || !format) {
        return std::nullopt;
      }
      format_seen = true;
      header.set_format(*format);
      continue;
    }
    if (!IsWellFormedLine(tokens)) {
      return std::nullopt;
    }
  }
}

std::optional<PlyFormat> PlyHeaderReader::ParseFormat(const std::vector<std::string_view>& tokens) {
  if (tokens.size() != 3 || tokens[2] != "1.0") {
    return std::nullopt;
  }
  if (tokens[1] == "ascii") {
    return PlyFormat::kAscii;
  }
  if (tokens[1] == "binary_little_endian") {
    return PlyFormat::kBinaryLittleEndian;
  }
  if (tokens[1] == "binary_big_endian") {
    return PlyFormat::kBinaryBigEndian;
  }
  return std::nullopt;
}

bool PlyHeaderReader::IsWellFormedLine(const std::vector<std::string_view>& tokens) {
  if (tokens[0] == "element") {
    if (tokens.size() != 3) {
      return false;
    }
    std::uint64_t count = 0;
    const char* count_end = tokens[2].data() + tokens[2].size();
    const std::from_chars_result parsed = std::from_chars(tokens[2].data(), count_end, count);
    return parsed.ec == std::errc() && parsed.ptr == count_end;
  }
  if (tokens[0] == "property") {
    return tokens.size() == 3 || (tokens.size() == kListPropertyTokenCount_ && tokens[1] == "list");
  }
  return false;
}

std::vector<std::string_view> PlyHeaderReader::Tokenize(std::string_view line) {
  std::vector<std::string_view> tokens;
  std::size_t begin = 0;
  while (begin < line.size()) {
    begin = line.find_first_not_of(" \t", begin);
    if (begin == std::string_view::npos) {
      break;
    }
    std::size_t end = line.find_first_of(" \t", begin);
    if (end == std::string_view::npos) {
      end = line.size();
    }
    tokens.push_back(line.substr(begin, end - begin));
    begin = end;
  }
  return tokens;
}

std::optional<PlyScalarType> PlyHeaderReader::ParseScalarType(std::string_view token) {
  if (token == "char" || token == "int8") {
    return PlyScalarType::kInt8;
  }
  if (token == "uchar" || token == "uint8") {
    return PlyScalarType::kUint8;
  }
  if (token == "short" || token == "int16") {
    return PlyScalarType::kInt16;
  }
  if (token == "ushort" || token == "uint16") {
    return PlyScalarType::kUint16;
  }
  if (token == "int" || token == "int32") {
    return PlyScalarType::kInt32;
  }
  if (token == "uint" || token == "uint32") {
    return PlyScalarType::kUint32;
  }
  if (token == "float" || token == "float32") {
    return PlyScalarType::kFloat32;
  }
  if (token == "double" || token == "float64") {
    return PlyScalarType::kFloat64;
  }
  return std::nullopt;
}

std::size_t PlyHeaderReader::ScalarSize(PlyScalarType type) {
  switch (type) {
    case PlyScalarType::kInt8:
    case PlyScalarType::kUint8:
      return sizeof(std::uint8_t);
    case PlyScalarType::kInt16:
    case PlyScalarType::kUint16:
      return sizeof(std::uint16_t);
    case PlyScalarType::kInt32:
    case PlyScalarType::kUint32:
    case PlyScalarType::kFloat32:
      return sizeof(float);
    case PlyScalarType::kFloat64:
      return sizeof(double);
  }
  return 0;
}

const PlyProperty* PlyElement::FindProperty(std::string_view property_name) const {
  for (const auto& property : properties_) {
    if (property.name() == property_name) {
      return &property;
    }
  }
  return nullptr;
}

const PlyElement* PlyHeader::FindElement(std::string_view element_name) const {
  for (const auto& element : elements_) {
    if (element.name() == element_name) {
      return &element;
    }
  }
  return nullptr;
}

const std::string& PlyProperty::name() const {
  return name_;
}

void PlyProperty::set_name(const std::string& name) {
  name_ = name;
}

PlyScalarType PlyProperty::type() const {
  return type_;
}

void PlyProperty::set_type(PlyScalarType type) {
  type_ = type;
}

bool PlyProperty::is_list() const {
  return is_list_;
}

void PlyProperty::set_is_list(bool is_list) {
  is_list_ = is_list;
}

PlyScalarType PlyProperty::count_type() const {
  return count_type_;
}

void PlyProperty::set_count_type(PlyScalarType count_type) {
  count_type_ = count_type;
}

const std::string& PlyElement::name() const {
  return name_;
}

void PlyElement::set_name(const std::string& name) {
  name_ = name;
}

std::uint64_t PlyElement::count() const {
  return count_;
}

void PlyElement::set_count(std::uint64_t count) {
  count_ = count;
}

const std::vector<PlyProperty>& PlyElement::properties() const {
  return properties_;
}

std::vector<PlyProperty>& PlyElement::properties() {
  return properties_;
}

void PlyElement::set_properties(const std::vector<PlyProperty>& properties) {
  properties_ = properties;
}

PlyFormat PlyHeader::format() const {
  return format_;
}

void PlyHeader::set_format(PlyFormat format) {
  format_ = format;
}

const std::vector<PlyElement>& PlyHeader::elements() const {
  return elements_;
}

std::vector<PlyElement>& PlyHeader::elements() {
  return elements_;
}

void PlyHeader::set_elements(const std::vector<PlyElement>& elements) {
  elements_ = elements;
}

const std::vector<std::string>& PlyHeader::comments() const {
  return comments_;
}

std::vector<std::string>& PlyHeader::comments() {
  return comments_;
}

void PlyHeader::set_comments(const std::vector<std::string>& comments) {
  comments_ = comments;
}

std::size_t PlyHeader::data_offset() const {
  return data_offset_;
}

void PlyHeader::set_data_offset(std::size_t data_offset) {
  data_offset_ = data_offset;
}

}  // namespace phase::core::io
