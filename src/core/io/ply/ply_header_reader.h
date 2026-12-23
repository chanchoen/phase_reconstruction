#ifndef CORE_IO_PLY_PLY_HEADER_READER_H_
#define CORE_IO_PLY_PLY_HEADER_READER_H_

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace phase::core::io {

enum class PlyFormat { kAscii, kBinaryLittleEndian, kBinaryBigEndian };

enum class PlyScalarType { kInt8, kUint8, kInt16, kUint16, kInt32, kUint32, kFloat32, kFloat64 };

class PlyProperty {
 public:
  const std::string& name() const;
  void set_name(const std::string& name);
  PlyScalarType type() const;
  void set_type(PlyScalarType type);
  bool is_list() const;
  void set_is_list(bool is_list);
  PlyScalarType count_type() const;
  void set_count_type(PlyScalarType count_type);

 private:
  std::string name_;
  PlyScalarType type_ = PlyScalarType::kFloat32;
  bool is_list_ = false;
  PlyScalarType count_type_ = PlyScalarType::kUint8;
};

class PlyElement {
 public:
  const PlyProperty* FindProperty(std::string_view property_name) const;

  const std::string& name() const;
  void set_name(const std::string& name);
  std::uint64_t count() const;
  void set_count(std::uint64_t count);
  const std::vector<PlyProperty>& properties() const;
  std::vector<PlyProperty>& properties();
  void set_properties(const std::vector<PlyProperty>& properties);

 private:
  std::string name_;
  std::uint64_t count_ = 0;
  std::vector<PlyProperty> properties_;
};

class PlyHeader {
 public:
  const PlyElement* FindElement(std::string_view element_name) const;

  PlyFormat format() const;
  void set_format(PlyFormat format);
  const std::vector<PlyElement>& elements() const;
  std::vector<PlyElement>& elements();
  void set_elements(const std::vector<PlyElement>& elements);
  const std::vector<std::string>& comments() const;
  std::vector<std::string>& comments();
  void set_comments(const std::vector<std::string>& comments);
  std::size_t data_offset() const;
  void set_data_offset(std::size_t data_offset);

 private:
  PlyFormat format_ = PlyFormat::kAscii;
  std::vector<PlyElement> elements_;
  std::vector<std::string> comments_;
  std::size_t data_offset_ = 0;
};

class PlyHeaderReader {
 public:
  static std::optional<PlyHeader> Run(const std::filesystem::path& path);
  static std::size_t ScalarSize(PlyScalarType type);

 private:
  static constexpr std::size_t kListPropertyTokenCount_ = 5;
  static std::optional<PlyHeader> ReadFraming(std::string_view prefix);
  static std::optional<PlyFormat> ParseFormat(const std::vector<std::string_view>& tokens);
  static bool IsWellFormedLine(const std::vector<std::string_view>& tokens);
  static std::vector<std::string_view> Tokenize(std::string_view line);
  static std::optional<PlyScalarType> ParseScalarType(std::string_view token);

  static constexpr std::size_t kMaxHeaderBytes_ = 1 << 20;
};

}  // namespace phase::core::io

#endif  // CORE_IO_PLY_PLY_HEADER_READER_H_
