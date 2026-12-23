#include "core/io/ply/mesh_ply_reader.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <exception>
#include <fstream>
#include <limits>
#include <utility>

namespace phase::core::io {

std::shared_ptr<domain::geometry::Mesh> MeshPlyReader::Run(const std::filesystem::path& path) {
  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    return nullptr;
  }
  std::optional<domain::geometry::Mesh> mesh = ReadMesh(&stream);
  if (!mesh || !mesh->IsValid()) {
    return nullptr;
  }
  return std::make_shared<domain::geometry::Mesh>(std::move(*mesh));
}

std::optional<domain::geometry::Mesh> MeshPlyReader::ReadMesh(std::istream* stream) {
  try {
    tinyply::PlyFile file;
    if (!file.parse_header(*stream)) {
      return std::nullopt;
    }
    const std::vector<tinyply::PlyElement> elements = file.get_elements();
    const std::optional<Layout> layout = CalculateLayout(elements);
    if (!layout) {
      return std::nullopt;
    }
    const std::vector<PlyColumnRequest> requests = CalculateRequests(*layout);
    const std::optional<PlyValueColumns> columns =
        file.is_binary_file() ? ReadBinaryColumns(&file, stream, requests)
                              : PlyAsciiColumnReader::Run(stream, elements, requests);
    if (!columns) {
      return std::nullopt;
    }
    return CalculateMesh(*layout, *columns);
  } catch (const std::exception&) {
    return std::nullopt;
  }
}

std::optional<MeshPlyReader::Layout> MeshPlyReader::CalculateLayout(
    const std::vector<tinyply::PlyElement>& elements) {
  const tinyply::PlyElement* vertex = FindElement(elements, kVertexElement_);
  if (vertex == nullptr) {
    return std::nullopt;
  }
  Layout layout;
  layout.vertex_count = vertex->size;
  layout.positions = FindFirstGroup(*vertex, {{"x", "y", "z"}});
  if (layout.positions.empty()) {
    return std::nullopt;
  }
  layout.normals = FindFirstGroup(*vertex, {{"nx", "ny", "nz"}});
  layout.colors = FindFirstGroup(*vertex, {{"red", "green", "blue"},
                                           {"r", "g", "b"},
                                           {"diffuse_red", "diffuse_green", "diffuse_blue"}});
  if (!layout.colors.empty()) {
    layout.color_type = FindProperty(*vertex, layout.colors.front())->propertyType;
  }
  layout.texture_coordinates = FindFirstGroup(
      *vertex, {{"s", "t"}, {"u", "v"}, {"texture_u", "texture_v"}, {"texture_s", "texture_t"}});
  const tinyply::PlyElement* face = FindElement(elements, kFaceElement_);
  if (face != nullptr && face->size > 0) {
    layout.face_property = FindFaceProperty(*face);
    layout.face_count = layout.face_property.empty() ? 0 : face->size;
  }
  return layout;
}

MeshPlyReader::NameGroup MeshPlyReader::FindFirstGroup(const tinyply::PlyElement& element,
                                                       const std::vector<NameGroup>& candidates) {
  for (const NameGroup& names : candidates) {
    bool has_all = true;
    for (const std::string& name : names) {
      const tinyply::PlyProperty* property = FindProperty(element, name);
      has_all = has_all && property != nullptr && !property->isList;
    }
    if (has_all) {
      return names;
    }
  }
  return {};
}

std::string MeshPlyReader::FindFaceProperty(const tinyply::PlyElement& face) {
  for (const char* name : {"vertex_indices", "vertex_index"}) {
    const tinyply::PlyProperty* property = FindProperty(face, name);
    if (property != nullptr && property->isList) {
      return name;
    }
  }
  return {};
}

const tinyply::PlyProperty* MeshPlyReader::FindProperty(const tinyply::PlyElement& element,
                                                        std::string_view name) {
  for (const tinyply::PlyProperty& property : element.properties) {
    if (property.name == name) {
      return &property;
    }
  }
  return nullptr;
}

const tinyply::PlyElement* MeshPlyReader::FindElement(
    const std::vector<tinyply::PlyElement>& elements, std::string_view name) {
  for (const tinyply::PlyElement& element : elements) {
    if (element.name == name) {
      return &element;
    }
  }
  return nullptr;
}

std::vector<PlyColumnRequest> MeshPlyReader::CalculateRequests(const Layout& layout) {
  std::vector<PlyColumnRequest> requests;
  for (const NameGroup* group :
       {&layout.positions, &layout.normals, &layout.colors, &layout.texture_coordinates}) {
    for (const std::string& name : *group) {
      requests.push_back(CreateRequest(kVertexElement_, name));
    }
  }
  if (layout.face_count > 0) {
    requests.push_back(CreateRequest(kFaceElement_, layout.face_property));
  }
  return requests;
}

PlyColumnRequest MeshPlyReader::CreateRequest(const char* element, const std::string& property) {
  PlyColumnRequest request;
  request.set_element(element);
  request.set_property(property);
  return request;
}

std::optional<PlyValueColumns> MeshPlyReader::ReadBinaryColumns(
    tinyply::PlyFile* file, std::istream* stream, const std::vector<PlyColumnRequest>& requests) {
  std::vector<std::shared_ptr<tinyply::PlyData>> data;
  for (const PlyColumnRequest& request : requests) {
    data.push_back(file->request_properties_from_element(request.element(), {request.property()}));
  }
  file->read(*stream);
  if (stream->fail()) {
    return std::nullopt;
  }
  PlyValueColumns columns;
  for (std::size_t index = 0; index < requests.size(); ++index) {
    const std::vector<double> values = CalculateValues(data[index]);
    columns[requests[index].Key()] =
        data[index]->isList ? CalculateCountPrefixedLists(values, data[index]->count) : values;
  }
  return columns;
}

std::vector<double> MeshPlyReader::CalculateValues(const std::shared_ptr<tinyply::PlyData>& data) {
  const std::size_t stride = CalculateStride(data->t);
  const std::size_t count = stride == 0 ? 0 : data->buffer.size_bytes() / stride;
  const std::uint8_t* bytes = data->buffer.get_const();
  std::vector<double> values(count);
  for (std::size_t index = 0; index < count; ++index) {
    values[index] = CalculateValue(bytes + index * stride, data->t);
  }
  return values;
}

std::vector<double> MeshPlyReader::CalculateCountPrefixedLists(const std::vector<double>& values,
                                                               std::size_t list_count) {
  if (list_count == 0 || values.size() % list_count != 0) {
    return {};
  }
  const std::size_t list_size = values.size() / list_count;
  std::vector<double> lists;
  lists.reserve(values.size() + list_count);
  for (std::size_t list = 0; list < list_count; ++list) {
    lists.push_back(static_cast<double>(list_size));
    lists.insert(lists.end(), values.begin() + static_cast<std::ptrdiff_t>(list * list_size),
                 values.begin() + static_cast<std::ptrdiff_t>((list + 1) * list_size));
  }
  return lists;
}

double MeshPlyReader::CalculateValue(const std::uint8_t* bytes, tinyply::Type type) {
  switch (type) {
    case tinyply::Type::INT8: {
      std::int8_t value = 0;
      std::memcpy(&value, bytes, sizeof(value));
      return value;
    }
    case tinyply::Type::UINT8:
      return *bytes;
    case tinyply::Type::INT16: {
      std::int16_t value = 0;
      std::memcpy(&value, bytes, sizeof(value));
      return value;
    }
    case tinyply::Type::UINT16: {
      std::uint16_t value = 0;
      std::memcpy(&value, bytes, sizeof(value));
      return value;
    }
    case tinyply::Type::INT32: {
      std::int32_t value = 0;
      std::memcpy(&value, bytes, sizeof(value));
      return value;
    }
    case tinyply::Type::UINT32: {
      std::uint32_t value = 0;
      std::memcpy(&value, bytes, sizeof(value));
      return value;
    }
    case tinyply::Type::FLOAT32: {
      float value = 0.0f;
      std::memcpy(&value, bytes, sizeof(value));
      return value;
    }
    case tinyply::Type::FLOAT64: {
      double value = 0.0;
      std::memcpy(&value, bytes, sizeof(value));
      return value;
    }
    case tinyply::Type::INVALID:
      return 0.0;
  }
  return 0.0;
}

std::size_t MeshPlyReader::CalculateStride(tinyply::Type type) {
  switch (type) {
    case tinyply::Type::INT8:
    case tinyply::Type::UINT8:
      return sizeof(std::uint8_t);
    case tinyply::Type::INT16:
    case tinyply::Type::UINT16:
      return sizeof(std::uint16_t);
    case tinyply::Type::INT32:
    case tinyply::Type::UINT32:
    case tinyply::Type::FLOAT32:
      return sizeof(std::uint32_t);
    case tinyply::Type::FLOAT64:
      return sizeof(double);
    case tinyply::Type::INVALID:
      return 0;
  }
  return 0;
}

std::optional<domain::geometry::Mesh> MeshPlyReader::CalculateMesh(const Layout& layout,
                                                                   const PlyValueColumns& columns) {
  const std::size_t count = layout.vertex_count;
  for (const NameGroup* group :
       {&layout.positions, &layout.normals, &layout.colors, &layout.texture_coordinates}) {
    if (!HasVertexCount(*group, count, columns)) {
      return std::nullopt;
    }
  }
  domain::geometry::Mesh mesh;
  mesh.points() = CalculateFloatColumns(layout.positions, count, columns);
  if (!layout.normals.empty()) {
    mesh.normals() = CalculateFloatColumns(layout.normals, count, columns);
  }
  if (!layout.colors.empty()) {
    mesh.colors() = CalculateColors(layout, columns);
  }
  if (!layout.texture_coordinates.empty()) {
    mesh.texture_coordinates() = CalculateFloatColumns(layout.texture_coordinates, count, columns);
  }
  if (layout.face_count > 0) {
    std::optional<std::vector<std::uint32_t>> indices = CalculateTriangles(
        columns.at(CreateRequest(kFaceElement_, layout.face_property).Key()), layout.face_count);
    if (!indices) {
      return std::nullopt;
    }
    mesh.indices() = std::move(*indices);
  }
  return mesh;
}

bool MeshPlyReader::HasVertexCount(const NameGroup& names, std::size_t count,
                                   const PlyValueColumns& columns) {
  for (const std::string& name : names) {
    const PlyValueColumns::const_iterator found =
        columns.find(CreateRequest(kVertexElement_, name).Key());
    if (found == columns.end() || found->second.size() != count) {
      return false;
    }
  }
  return true;
}

Eigen::MatrixXf MeshPlyReader::CalculateFloatColumns(const NameGroup& names, std::size_t count,
                                                     const PlyValueColumns& columns) {
  Eigen::MatrixXf matrix(static_cast<Eigen::Index>(count), static_cast<Eigen::Index>(names.size()));
  for (std::size_t column = 0; column < names.size(); ++column) {
    const std::vector<double>& values =
        columns.at(CreateRequest(kVertexElement_, names[column]).Key());
    for (std::size_t row = 0; row < count; ++row) {
      matrix(static_cast<Eigen::Index>(row), static_cast<Eigen::Index>(column)) =
          static_cast<float>(values[row]);
    }
  }
  return matrix;
}

Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> MeshPlyReader::CalculateColors(
    const Layout& layout, const PlyValueColumns& columns) {
  Eigen::Matrix<std::uint8_t, Eigen::Dynamic, 3> colors(
      static_cast<Eigen::Index>(layout.vertex_count), 3);
  for (std::size_t channel = 0; channel < layout.colors.size(); ++channel) {
    const std::vector<double>& values =
        columns.at(CreateRequest(kVertexElement_, layout.colors[channel]).Key());
    for (std::size_t row = 0; row < layout.vertex_count; ++row) {
      colors(static_cast<Eigen::Index>(row), static_cast<Eigen::Index>(channel)) =
          CalculateColorByte(values[row], layout.color_type);
    }
  }
  return colors;
}

std::optional<std::vector<std::uint32_t>> MeshPlyReader::CalculateTriangles(
    const std::vector<double>& count_prefixed_faces, std::size_t face_count) {
  std::vector<std::uint32_t> indices;
  std::size_t cursor = 0;
  for (std::size_t face = 0; face < face_count; ++face) {
    if (cursor >= count_prefixed_faces.size()) {
      return std::nullopt;
    }
    const std::size_t corner_count = static_cast<std::size_t>(count_prefixed_faces[cursor]);
    const std::size_t first = cursor + 1;
    cursor = first + corner_count;
    if (cursor > count_prefixed_faces.size()) {
      return std::nullopt;
    }
    for (std::size_t corner = first; corner < cursor; ++corner) {
      if (!IsVertexIndex(count_prefixed_faces[corner])) {
        return std::nullopt;
      }
    }
    for (std::size_t corner = first + 1; corner + 1 < cursor; ++corner) {
      indices.push_back(static_cast<std::uint32_t>(count_prefixed_faces[first]));
      indices.push_back(static_cast<std::uint32_t>(count_prefixed_faces[corner]));
      indices.push_back(static_cast<std::uint32_t>(count_prefixed_faces[corner + 1]));
    }
  }
  return indices;
}

bool MeshPlyReader::IsVertexIndex(double value) {
  return value >= 0.0 && value <= static_cast<double>(std::numeric_limits<std::uint32_t>::max());
}

std::uint8_t MeshPlyReader::CalculateColorByte(double value, tinyply::Type type) {
  if (!std::isfinite(value)) {
    return 0;
  }
  double scaled = value;
  if (type == tinyply::Type::FLOAT32 || type == tinyply::Type::FLOAT64) {
    scaled = std::round(value * kColorByteScale_);
  } else if (type == tinyply::Type::UINT16) {
    scaled = std::round(value / kUint16PerByte_);
  }
  return static_cast<std::uint8_t>(std::clamp(scaled, 0.0, kColorByteScale_));
}

}  // namespace phase::core::io
