#include "rendering/GltfMeshLoader.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <string>
#include <utility>

namespace {
constexpr std::uint32_t kGlbMagic = 0x46546C67;
constexpr std::uint32_t kJsonChunk = 0x4E4F534A;
constexpr std::uint32_t kBinChunk = 0x004E4942;
constexpr int kFloat = 5126;
constexpr int kUnsignedByte = 5121;
constexpr int kUnsignedShort = 5123;
constexpr int kUnsignedInt = 5125;

struct JsonValue {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    bool boolean = false;
    double number = 0.0;
    std::string text{};
    std::vector<JsonValue> array{};
    std::map<std::string, JsonValue> object{};
};

class JsonParser {
public:
    explicit JsonParser(const std::string& source) : source_(source) {}

    bool Parse(JsonValue& out) {
        SkipWhitespace();
        if (!ParseValue(out)) return false;
        SkipWhitespace();
        return pos_ == source_.size();
    }

private:
    bool ParseValue(JsonValue& out) {
        SkipWhitespace();
        if (pos_ >= source_.size()) return false;
        const char c = source_[pos_];
        if (c == '{') return ParseObject(out);
        if (c == '[') return ParseArray(out);
        if (c == '"') {
            out.type = JsonValue::Type::String;
            return ParseString(out.text);
        }
        if (c == 't' && Match("true")) {
            out.type = JsonValue::Type::Bool;
            out.boolean = true;
            return true;
        }
        if (c == 'f' && Match("false")) {
            out.type = JsonValue::Type::Bool;
            out.boolean = false;
            return true;
        }
        if (c == 'n' && Match("null")) {
            out.type = JsonValue::Type::Null;
            return true;
        }
        return ParseNumber(out);
    }

    bool ParseObject(JsonValue& out) {
        out.type = JsonValue::Type::Object;
        ++pos_;
        SkipWhitespace();
        if (Consume('}')) return true;
        while (pos_ < source_.size()) {
            std::string key;
            if (!ParseString(key)) return false;
            SkipWhitespace();
            if (!Consume(':')) return false;
            JsonValue value;
            if (!ParseValue(value)) return false;
            out.object[key] = std::move(value);
            SkipWhitespace();
            if (Consume('}')) return true;
            if (!Consume(',')) return false;
            SkipWhitespace();
        }
        return false;
    }

    bool ParseArray(JsonValue& out) {
        out.type = JsonValue::Type::Array;
        ++pos_;
        SkipWhitespace();
        if (Consume(']')) return true;
        while (pos_ < source_.size()) {
            JsonValue value;
            if (!ParseValue(value)) return false;
            out.array.push_back(std::move(value));
            SkipWhitespace();
            if (Consume(']')) return true;
            if (!Consume(',')) return false;
            SkipWhitespace();
        }
        return false;
    }

    bool ParseString(std::string& out) {
        if (!Consume('"')) return false;
        out.clear();
        while (pos_ < source_.size()) {
            const char c = source_[pos_++];
            if (c == '"') return true;
            if (c != '\\') {
                out.push_back(c);
                continue;
            }
            if (pos_ >= source_.size()) return false;
            const char escaped = source_[pos_++];
            switch (escaped) {
                case '"':
                case '\\':
                case '/':
                    out.push_back(escaped);
                    break;
                case 'b':
                    out.push_back('\b');
                    break;
                case 'f':
                    out.push_back('\f');
                    break;
                case 'n':
                    out.push_back('\n');
                    break;
                case 'r':
                    out.push_back('\r');
                    break;
                case 't':
                    out.push_back('\t');
                    break;
                default:
                    return false;
            }
        }
        return false;
    }

    bool ParseNumber(JsonValue& out) {
        const char* begin = source_.c_str() + pos_;
        char* end = nullptr;
        const double value = std::strtod(begin, &end);
        if (end == begin) return false;
        pos_ = static_cast<std::size_t>(end - source_.c_str());
        out.type = JsonValue::Type::Number;
        out.number = value;
        return true;
    }

    bool Match(const char* token) {
        const std::size_t len = std::strlen(token);
        if (source_.compare(pos_, len, token) != 0) return false;
        pos_ += len;
        return true;
    }

    bool Consume(char expected) {
        if (pos_ >= source_.size() || source_[pos_] != expected) return false;
        ++pos_;
        return true;
    }

    void SkipWhitespace() {
        while (pos_ < source_.size() && std::isspace(static_cast<unsigned char>(source_[pos_]))) ++pos_;
    }

    const std::string& source_;
    std::size_t pos_ = 0;
};

struct BufferViewSpec {
    std::size_t byteOffset = 0;
    std::size_t byteLength = 0;
    std::size_t byteStride = 0;
};

struct AccessorSpec {
    int bufferView = -1;
    std::size_t byteOffset = 0;
    int componentType = 0;
    std::size_t count = 0;
    std::string type{};
};

const JsonValue* Member(const JsonValue& value, const char* key) {
    if (value.type != JsonValue::Type::Object) return nullptr;
    const auto it = value.object.find(key);
    return it == value.object.end() ? nullptr : &it->second;
}

const JsonValue* ArrayMember(const JsonValue& value, const char* key) {
    const JsonValue* member = Member(value, key);
    return member != nullptr && member->type == JsonValue::Type::Array ? member : nullptr;
}

const JsonValue* ObjectMember(const JsonValue& value, const char* key) {
    const JsonValue* member = Member(value, key);
    return member != nullptr && member->type == JsonValue::Type::Object ? member : nullptr;
}

int IntMember(const JsonValue& value, const char* key, int fallback = -1) {
    const JsonValue* member = Member(value, key);
    return member != nullptr && member->type == JsonValue::Type::Number ? static_cast<int>(member->number) : fallback;
}

std::size_t SizeMember(const JsonValue& value, const char* key, std::size_t fallback = 0) {
    const JsonValue* member = Member(value, key);
    return member != nullptr && member->type == JsonValue::Type::Number ? static_cast<std::size_t>(member->number) : fallback;
}

std::string StringMember(const JsonValue& value, const char* key, const char* fallback = "") {
    const JsonValue* member = Member(value, key);
    return member != nullptr && member->type == JsonValue::Type::String ? member->text : std::string{fallback};
}

float NumberAt(const JsonValue& array, std::size_t index, float fallback = 0.0F) {
    if (array.type != JsonValue::Type::Array || index >= array.array.size() ||
        array.array[index].type != JsonValue::Type::Number) {
        return fallback;
    }
    return static_cast<float>(array.array[index].number);
}

std::uint32_t ReadU32(const std::vector<unsigned char>& bytes, std::size_t offset) {
    if (offset + 4 > bytes.size()) return 0;
    std::uint32_t value = 0;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}

float ReadF32(const std::vector<unsigned char>& bytes, std::size_t offset) {
    if (offset + 4 > bytes.size()) return 0.0F;
    float value = 0.0F;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}

std::uint16_t ReadU16(const std::vector<unsigned char>& bytes, std::size_t offset) {
    if (offset + 2 > bytes.size()) return 0;
    std::uint16_t value = 0;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}

int ComponentSize(int componentType) {
    switch (componentType) {
        case kFloat:
        case kUnsignedInt:
            return 4;
        case kUnsignedShort:
            return 2;
        case kUnsignedByte:
            return 1;
        default:
            return 0;
    }
}

int ComponentCount(const std::string& type) {
    if (type == "SCALAR") return 1;
    if (type == "VEC2") return 2;
    if (type == "VEC3") return 3;
    if (type == "VEC4") return 4;
    if (type == "MAT4") return 16;
    return 0;
}

std::size_t AccessorOffset(const std::vector<BufferViewSpec>& views,
                           const std::vector<AccessorSpec>& accessors,
                           int accessorIndex,
                           std::size_t element,
                           int component) {
    if (accessorIndex < 0 || accessorIndex >= static_cast<int>(accessors.size())) return 0;
    const AccessorSpec& accessor = accessors[static_cast<std::size_t>(accessorIndex)];
    if (accessor.bufferView < 0 || accessor.bufferView >= static_cast<int>(views.size())) return 0;
    const BufferViewSpec& view = views[static_cast<std::size_t>(accessor.bufferView)];
    const int componentSize = ComponentSize(accessor.componentType);
    const int componentCount = ComponentCount(accessor.type);
    const std::size_t stride = view.byteStride > 0 ? view.byteStride : static_cast<std::size_t>(componentSize * componentCount);
    return view.byteOffset + accessor.byteOffset + element * stride + static_cast<std::size_t>(component * componentSize);
}

float ReadAccessorFloat(const std::vector<unsigned char>& bin,
                        const std::vector<BufferViewSpec>& views,
                        const std::vector<AccessorSpec>& accessors,
                        int accessorIndex,
                        std::size_t element,
                        int component) {
    const AccessorSpec& accessor = accessors[static_cast<std::size_t>(accessorIndex)];
    const std::size_t offset = AccessorOffset(views, accessors, accessorIndex, element, component);
    if (accessor.componentType == kFloat) return ReadF32(bin, offset);
    if (accessor.componentType == kUnsignedShort) return static_cast<float>(ReadU16(bin, offset));
    if (accessor.componentType == kUnsignedByte && offset < bin.size()) return static_cast<float>(bin[offset]);
    if (accessor.componentType == kUnsignedInt) return static_cast<float>(ReadU32(bin, offset));
    return 0.0F;
}

unsigned int ReadAccessorUInt(const std::vector<unsigned char>& bin,
                              const std::vector<BufferViewSpec>& views,
                              const std::vector<AccessorSpec>& accessors,
                              int accessorIndex,
                              std::size_t element,
                              int component = 0) {
    const AccessorSpec& accessor = accessors[static_cast<std::size_t>(accessorIndex)];
    const std::size_t offset = AccessorOffset(views, accessors, accessorIndex, element, component);
    if (accessor.componentType == kUnsignedShort) return ReadU16(bin, offset);
    if (accessor.componentType == kUnsignedByte && offset < bin.size()) return bin[offset];
    if (accessor.componentType == kUnsignedInt) return ReadU32(bin, offset);
    if (accessor.componentType == kFloat) return static_cast<unsigned int>(ReadF32(bin, offset));
    return 0;
}

std::array<float, 16> Identity() {
    std::array<float, 16> m{};
    m[0] = 1.0F;
    m[5] = 1.0F;
    m[10] = 1.0F;
    m[15] = 1.0F;
    return m;
}

std::array<float, 16> Multiply(const std::array<float, 16>& a, const std::array<float, 16>& b) {
    std::array<float, 16> out{};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            out[static_cast<std::size_t>(col * 4 + row)] =
                a[0 * 4 + row] * b[col * 4 + 0] + a[1 * 4 + row] * b[col * 4 + 1] +
                a[2 * 4 + row] * b[col * 4 + 2] + a[3 * 4 + row] * b[col * 4 + 3];
        }
    }
    return out;
}

GltfMeshPoint TransformPoint(const std::array<float, 16>& m, GltfMeshPoint p) {
    return GltfMeshPoint{m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
                         m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
                         m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]};
}

std::array<float, 4> NormalizeQuat(std::array<float, 4> q) {
    const float lenSq = std::max(0.000001F, q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    const float inv = 1.0F / std::sqrt(lenSq);
    q[0] *= inv;
    q[1] *= inv;
    q[2] *= inv;
    q[3] *= inv;
    return q;
}

std::array<float, 16> MatrixFromTrs(const std::array<float, 3>& t,
                                    const std::array<float, 4>& rotation,
                                    const std::array<float, 3>& s) {
    const auto q = NormalizeQuat(rotation);
    const float x = q[0];
    const float y = q[1];
    const float z = q[2];
    const float w = q[3];
    std::array<float, 16> m = Identity();
    m[0] = (1.0F - 2.0F * y * y - 2.0F * z * z) * s[0];
    m[1] = (2.0F * x * y + 2.0F * w * z) * s[0];
    m[2] = (2.0F * x * z - 2.0F * w * y) * s[0];
    m[4] = (2.0F * x * y - 2.0F * w * z) * s[1];
    m[5] = (1.0F - 2.0F * x * x - 2.0F * z * z) * s[1];
    m[6] = (2.0F * y * z + 2.0F * w * x) * s[1];
    m[8] = (2.0F * x * z + 2.0F * w * y) * s[2];
    m[9] = (2.0F * y * z - 2.0F * w * x) * s[2];
    m[10] = (1.0F - 2.0F * x * x - 2.0F * y * y) * s[2];
    m[12] = t[0];
    m[13] = t[1];
    m[14] = t[2];
    return m;
}

void SampleChannel(const GltfAnimationChannel& channel, float timeSeconds, float* out, int components) {
    if (channel.times.empty() || channel.values.size() < static_cast<std::size_t>(components)) return;
    const float duration = std::max(0.0F, channel.times.back());
    float t = duration > 0.0F ? std::fmod(timeSeconds, duration) : timeSeconds;
    if (t < channel.times.front()) t = channel.times.front();

    std::size_t before = 0;
    while (before + 1 < channel.times.size() && channel.times[before + 1] < t) ++before;
    const std::size_t after = std::min(before + 1, channel.times.size() - 1);
    const float t0 = channel.times[before];
    const float t1 = channel.times[after];
    const float alpha = t1 > t0 ? std::clamp((t - t0) / (t1 - t0), 0.0F, 1.0F) : 0.0F;
    for (int c = 0; c < components; ++c) {
        const float a = channel.values[before * static_cast<std::size_t>(components) + static_cast<std::size_t>(c)];
        const float b = channel.values[after * static_cast<std::size_t>(components) + static_cast<std::size_t>(c)];
        out[c] = a + (b - a) * alpha;
    }
}

std::vector<std::array<float, 16>> BuildGlobalMatrices(const LoadedGltfMesh& mesh, float timeSeconds) {
    std::vector<std::array<float, 3>> translations(mesh.nodes.size());
    std::vector<std::array<float, 4>> rotations(mesh.nodes.size());
    std::vector<std::array<float, 3>> scales(mesh.nodes.size());
    std::vector<bool> animated(mesh.nodes.size(), false);
    for (std::size_t i = 0; i < mesh.nodes.size(); ++i) {
        translations[i] = mesh.nodes[i].translation;
        rotations[i] = mesh.nodes[i].rotation;
        scales[i] = mesh.nodes[i].scale;
    }
    for (const GltfAnimationChannel& channel : mesh.animationChannels) {
        if (channel.node < 0 || channel.node >= static_cast<int>(mesh.nodes.size())) continue;
        const std::size_t node = static_cast<std::size_t>(channel.node);
        animated[node] = true;
        if (channel.path == GltfAnimationPath::Translation) {
            SampleChannel(channel, timeSeconds, translations[node].data(), 3);
        } else if (channel.path == GltfAnimationPath::Scale) {
            SampleChannel(channel, timeSeconds, scales[node].data(), 3);
        } else {
            SampleChannel(channel, timeSeconds, rotations[node].data(), 4);
            rotations[node] = NormalizeQuat(rotations[node]);
        }
    }

    std::vector<std::array<float, 16>> local(mesh.nodes.size(), Identity());
    for (std::size_t i = 0; i < mesh.nodes.size(); ++i) {
        local[i] = mesh.nodes[i].hasMatrix && !animated[i] ? mesh.nodes[i].matrix
                                                           : MatrixFromTrs(translations[i], rotations[i], scales[i]);
    }

    std::vector<std::array<float, 16>> global(mesh.nodes.size(), Identity());
    std::vector<bool> visited(mesh.nodes.size(), false);
    auto compute = [&](auto&& self, int node) -> std::array<float, 16> {
        if (node < 0 || node >= static_cast<int>(mesh.nodes.size())) return Identity();
        const std::size_t index = static_cast<std::size_t>(node);
        if (visited[index]) return global[index];
        const int parent = mesh.nodes[index].parent;
        global[index] = parent >= 0 ? Multiply(self(self, parent), local[index]) : local[index];
        visited[index] = true;
        return global[index];
    };
    for (int i = 0; i < static_cast<int>(mesh.nodes.size()); ++i) compute(compute, i);
    return global;
}

bool ParseBufferViews(const JsonValue& root, std::vector<BufferViewSpec>& views) {
    const JsonValue* bufferViews = ArrayMember(root, "bufferViews");
    if (bufferViews == nullptr) return false;
    for (const JsonValue& item : bufferViews->array) {
        views.push_back(BufferViewSpec{SizeMember(item, "byteOffset"), SizeMember(item, "byteLength"),
                                       SizeMember(item, "byteStride")});
    }
    return !views.empty();
}

bool ParseAccessors(const JsonValue& root, std::vector<AccessorSpec>& accessors) {
    const JsonValue* jsonAccessors = ArrayMember(root, "accessors");
    if (jsonAccessors == nullptr) return false;
    for (const JsonValue& item : jsonAccessors->array) {
        AccessorSpec accessor{};
        accessor.bufferView = IntMember(item, "bufferView");
        accessor.byteOffset = SizeMember(item, "byteOffset");
        accessor.componentType = IntMember(item, "componentType");
        accessor.count = SizeMember(item, "count");
        accessor.type = StringMember(item, "type");
        accessors.push_back(accessor);
    }
    return !accessors.empty();
}

void ParseNodes(const JsonValue& root, LoadedGltfMesh& out) {
    const JsonValue* nodes = ArrayMember(root, "nodes");
    if (nodes == nullptr) return;
    out.nodes.resize(nodes->array.size());
    for (std::size_t i = 0; i < nodes->array.size(); ++i) {
        const JsonValue& item = nodes->array[i];
        GltfNodePose node{};
        node.matrix = Identity();
        node.translation = {0.0F, 0.0F, 0.0F};
        node.rotation = {0.0F, 0.0F, 0.0F, 1.0F};
        node.scale = {1.0F, 1.0F, 1.0F};
        node.mesh = IntMember(item, "mesh");
        node.skin = IntMember(item, "skin");
        if (const JsonValue* matrix = ArrayMember(item, "matrix"); matrix != nullptr && matrix->array.size() >= 16) {
            node.hasMatrix = true;
            for (std::size_t k = 0; k < 16; ++k) node.matrix[k] = NumberAt(*matrix, k);
        }
        if (const JsonValue* translation = ArrayMember(item, "translation"); translation != nullptr && translation->array.size() >= 3) {
            for (std::size_t k = 0; k < 3; ++k) node.translation[k] = NumberAt(*translation, k);
        }
        if (const JsonValue* rotation = ArrayMember(item, "rotation"); rotation != nullptr && rotation->array.size() >= 4) {
            for (std::size_t k = 0; k < 4; ++k) node.rotation[k] = NumberAt(*rotation, k);
        }
        if (const JsonValue* scale = ArrayMember(item, "scale"); scale != nullptr && scale->array.size() >= 3) {
            for (std::size_t k = 0; k < 3; ++k) node.scale[k] = NumberAt(*scale, k);
        }
        if (const JsonValue* children = ArrayMember(item, "children"); children != nullptr) {
            for (const JsonValue& child : children->array) {
                if (child.type == JsonValue::Type::Number) node.children.push_back(static_cast<int>(child.number));
            }
        }
        out.nodes[i] = std::move(node);
    }
    for (std::size_t parent = 0; parent < out.nodes.size(); ++parent) {
        for (int child : out.nodes[parent].children) {
            if (child >= 0 && child < static_cast<int>(out.nodes.size())) out.nodes[static_cast<std::size_t>(child)].parent = static_cast<int>(parent);
        }
    }
}

void ParseMaterials(const JsonValue& root, int materialIndex, LoadedGltfMesh& out) {
    const JsonValue* materials = ArrayMember(root, "materials");
    if (materials == nullptr || materialIndex < 0 || materialIndex >= static_cast<int>(materials->array.size())) return;
    const JsonValue* pbr = ObjectMember(materials->array[static_cast<std::size_t>(materialIndex)], "pbrMetallicRoughness");
    const JsonValue* color = pbr != nullptr ? ArrayMember(*pbr, "baseColorFactor") : nullptr;
    if (color == nullptr || color->array.size() < 3) return;
    out.baseColorR = NumberAt(*color, 0, out.baseColorR);
    out.baseColorG = NumberAt(*color, 1, out.baseColorG);
    out.baseColorB = NumberAt(*color, 2, out.baseColorB);
}

bool ParseMeshPrimitive(const JsonValue& root,
                        const std::vector<unsigned char>& bin,
                        const std::vector<BufferViewSpec>& views,
                        const std::vector<AccessorSpec>& accessors,
                        LoadedGltfMesh& out) {
    const JsonValue* meshes = ArrayMember(root, "meshes");
    if (meshes == nullptr || meshes->array.empty()) return false;
    const JsonValue* primitives = ArrayMember(meshes->array[0], "primitives");
    if (primitives == nullptr || primitives->array.empty()) return false;
    const JsonValue& primitive = primitives->array[0];
    const JsonValue* attributes = ObjectMember(primitive, "attributes");
    if (attributes == nullptr) return false;
    const int positionAccessor = IntMember(*attributes, "POSITION");
    const int jointsAccessor = IntMember(*attributes, "JOINTS_0");
    const int weightsAccessor = IntMember(*attributes, "WEIGHTS_0");
    const int indicesAccessor = IntMember(primitive, "indices");
    if (positionAccessor < 0 || positionAccessor >= static_cast<int>(accessors.size())) return false;

    const std::size_t vertexCount = accessors[static_cast<std::size_t>(positionAccessor)].count;
    out.vertices.resize(vertexCount);
    for (std::size_t i = 0; i < vertexCount; ++i) {
        GltfMeshVertex vertex{};
        vertex.position = GltfMeshPoint{ReadAccessorFloat(bin, views, accessors, positionAccessor, i, 0),
                                        ReadAccessorFloat(bin, views, accessors, positionAccessor, i, 1),
                                        ReadAccessorFloat(bin, views, accessors, positionAccessor, i, 2)};
        if (jointsAccessor >= 0 && jointsAccessor < static_cast<int>(accessors.size())) {
            for (int k = 0; k < 4; ++k) {
                vertex.joints[static_cast<std::size_t>(k)] =
                    static_cast<unsigned short>(ReadAccessorUInt(bin, views, accessors, jointsAccessor, i, k));
            }
            vertex.skinned = true;
        }
        if (weightsAccessor >= 0 && weightsAccessor < static_cast<int>(accessors.size())) {
            float total = 0.0F;
            for (int k = 0; k < 4; ++k) {
                vertex.weights[static_cast<std::size_t>(k)] = ReadAccessorFloat(bin, views, accessors, weightsAccessor, i, k);
                total += vertex.weights[static_cast<std::size_t>(k)];
            }
            if (total > 0.00001F) {
                for (float& weight : vertex.weights) weight /= total;
            }
        }
        out.vertices[i] = vertex;
    }

    if (indicesAccessor >= 0 && indicesAccessor < static_cast<int>(accessors.size())) {
        const AccessorSpec& accessor = accessors[static_cast<std::size_t>(indicesAccessor)];
        out.indices.reserve(accessor.count);
        for (std::size_t i = 0; i < accessor.count; ++i) out.indices.push_back(ReadAccessorUInt(bin, views, accessors, indicesAccessor, i));
    } else {
        out.indices.reserve(vertexCount);
        for (std::size_t i = 0; i < vertexCount; ++i) out.indices.push_back(static_cast<unsigned int>(i));
    }

    ParseMaterials(root, IntMember(primitive, "material"), out);
    for (std::size_t i = 0; i < out.nodes.size(); ++i) {
        if (out.nodes[i].mesh == 0) {
            out.meshNode = static_cast<int>(i);
            out.skin = out.nodes[i].skin;
            break;
        }
    }
    return out.HasTriangles();
}

void ParseSkins(const JsonValue& root,
                const std::vector<unsigned char>& bin,
                const std::vector<BufferViewSpec>& views,
                const std::vector<AccessorSpec>& accessors,
                LoadedGltfMesh& out) {
    const JsonValue* skins = ArrayMember(root, "skins");
    if (skins == nullptr) return;
    for (const JsonValue& skinJson : skins->array) {
        GltfSkinData skin{};
        if (const JsonValue* joints = ArrayMember(skinJson, "joints"); joints != nullptr) {
            for (const JsonValue& joint : joints->array) {
                if (joint.type == JsonValue::Type::Number) skin.joints.push_back(static_cast<int>(joint.number));
            }
        }
        const int inverseAccessor = IntMember(skinJson, "inverseBindMatrices");
        if (inverseAccessor >= 0 && inverseAccessor < static_cast<int>(accessors.size())) {
            const AccessorSpec& accessor = accessors[static_cast<std::size_t>(inverseAccessor)];
            for (std::size_t i = 0; i < accessor.count; ++i) {
                std::array<float, 16> matrix{};
                for (int c = 0; c < 16; ++c) matrix[static_cast<std::size_t>(c)] = ReadAccessorFloat(bin, views, accessors, inverseAccessor, i, c);
                skin.inverseBindMatrices.push_back(matrix);
            }
        }
        while (skin.inverseBindMatrices.size() < skin.joints.size()) skin.inverseBindMatrices.push_back(Identity());
        out.skins.push_back(std::move(skin));
    }
}

void ReadAccessorVector(const std::vector<unsigned char>& bin,
                        const std::vector<BufferViewSpec>& views,
                        const std::vector<AccessorSpec>& accessors,
                        int accessorIndex,
                        std::vector<float>& out) {
    if (accessorIndex < 0 || accessorIndex >= static_cast<int>(accessors.size())) return;
    const AccessorSpec& accessor = accessors[static_cast<std::size_t>(accessorIndex)];
    const int components = ComponentCount(accessor.type);
    out.reserve(accessor.count * static_cast<std::size_t>(components));
    for (std::size_t i = 0; i < accessor.count; ++i) {
        for (int c = 0; c < components; ++c) out.push_back(ReadAccessorFloat(bin, views, accessors, accessorIndex, i, c));
    }
}

void ParseAnimations(const JsonValue& root,
                     const std::vector<unsigned char>& bin,
                     const std::vector<BufferViewSpec>& views,
                     const std::vector<AccessorSpec>& accessors,
                     LoadedGltfMesh& out) {
    const JsonValue* animations = ArrayMember(root, "animations");
    if (animations == nullptr) return;
    for (const JsonValue& animation : animations->array) {
        const JsonValue* samplers = ArrayMember(animation, "samplers");
        const JsonValue* channels = ArrayMember(animation, "channels");
        if (samplers == nullptr || channels == nullptr) continue;
        for (const JsonValue& channelJson : channels->array) {
            const int samplerIndex = IntMember(channelJson, "sampler");
            if (samplerIndex < 0 || samplerIndex >= static_cast<int>(samplers->array.size())) continue;
            const JsonValue* target = ObjectMember(channelJson, "target");
            if (target == nullptr) continue;
            const std::string path = StringMember(*target, "path");
            GltfAnimationChannel channel{};
            channel.node = IntMember(*target, "node");
            channel.path = path == "rotation" ? GltfAnimationPath::Rotation
                                               : (path == "scale" ? GltfAnimationPath::Scale : GltfAnimationPath::Translation);
            const JsonValue& sampler = samplers->array[static_cast<std::size_t>(samplerIndex)];
            ReadAccessorVector(bin, views, accessors, IntMember(sampler, "input"), channel.times);
            ReadAccessorVector(bin, views, accessors, IntMember(sampler, "output"), channel.values);
            if (!channel.times.empty() && !channel.values.empty()) {
                out.animationChannels.push_back(std::move(channel));
                out.hasAnimation = true;
            }
        }
    }
}

void ComputeBounds(LoadedGltfMesh& out) {
    std::vector<GltfMeshPoint> points;
    if (!GltfMeshLoader::BuildTrianglePositions(out, 0.0F, points) || points.empty()) return;
    GltfMeshPoint minPoint{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(),
                           std::numeric_limits<float>::max()};
    GltfMeshPoint maxPoint{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(),
                           -std::numeric_limits<float>::max()};
    for (GltfMeshPoint p : points) {
        minPoint.x = std::min(minPoint.x, p.x);
        minPoint.y = std::min(minPoint.y, p.y);
        minPoint.z = std::min(minPoint.z, p.z);
        maxPoint.x = std::max(maxPoint.x, p.x);
        maxPoint.y = std::max(maxPoint.y, p.y);
        maxPoint.z = std::max(maxPoint.z, p.z);
    }
    out.min = minPoint;
    out.max = maxPoint;
}
}  // namespace

bool GltfMeshLoader::LoadGlb(const char* path, LoadedGltfMesh& out) {
    out = LoadedGltfMesh{};
    if (path == nullptr || path[0] == '\0') return false;

    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (bytes.size() < 20 || ReadU32(bytes, 0) != kGlbMagic || ReadU32(bytes, 4) != 2) return false;

    std::string jsonText;
    std::vector<unsigned char> bin;
    std::size_t offset = 12;
    while (offset + 8 <= bytes.size()) {
        const std::uint32_t chunkLength = ReadU32(bytes, offset);
        const std::uint32_t chunkType = ReadU32(bytes, offset + 4);
        offset += 8;
        if (offset + chunkLength > bytes.size()) return false;
        if (chunkType == kJsonChunk) {
            jsonText.assign(reinterpret_cast<const char*>(bytes.data() + offset), chunkLength);
            while (!jsonText.empty() && (jsonText.back() == '\0' || std::isspace(static_cast<unsigned char>(jsonText.back())))) {
                jsonText.pop_back();
            }
        } else if (chunkType == kBinChunk) {
            bin.assign(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                       bytes.begin() + static_cast<std::ptrdiff_t>(offset + chunkLength));
        }
        offset += chunkLength;
    }
    if (jsonText.empty() || bin.empty()) return false;

    JsonValue root;
    JsonParser parser(jsonText);
    if (!parser.Parse(root)) return false;

    std::vector<BufferViewSpec> views;
    std::vector<AccessorSpec> accessors;
    if (!ParseBufferViews(root, views) || !ParseAccessors(root, accessors)) return false;
    ParseNodes(root, out);
    if (!ParseMeshPrimitive(root, bin, views, accessors, out)) return false;
    ParseSkins(root, bin, views, accessors, out);
    ParseAnimations(root, bin, views, accessors, out);
    ComputeBounds(out);
    return out.HasTriangles();
}

bool GltfMeshLoader::BuildTrianglePositions(const LoadedGltfMesh& mesh,
                                            float timeSeconds,
                                            std::vector<GltfMeshPoint>& out) {
    out.clear();
    if (!mesh.HasTriangles()) return false;
    const std::vector<std::array<float, 16>> global = BuildGlobalMatrices(mesh, timeSeconds);
    const std::array<float, 16> meshMatrix =
        mesh.meshNode >= 0 && mesh.meshNode < static_cast<int>(global.size()) ? global[static_cast<std::size_t>(mesh.meshNode)]
                                                                              : Identity();

    const GltfSkinData* skin = nullptr;
    if (mesh.skin >= 0 && mesh.skin < static_cast<int>(mesh.skins.size())) skin = &mesh.skins[static_cast<std::size_t>(mesh.skin)];

    auto vertexPosition = [&](unsigned int index) {
        if (index >= mesh.vertices.size()) return GltfMeshPoint{};
        const GltfMeshVertex& vertex = mesh.vertices[index];
        if (skin != nullptr && vertex.skinned) {
            GltfMeshPoint blended{};
            float totalWeight = 0.0F;
            for (int k = 0; k < 4; ++k) {
                const float weight = vertex.weights[static_cast<std::size_t>(k)];
                const unsigned short jointSlot = vertex.joints[static_cast<std::size_t>(k)];
                if (weight <= 0.0F || jointSlot >= skin->joints.size()) continue;
                const int nodeIndex = skin->joints[static_cast<std::size_t>(jointSlot)];
                if (nodeIndex < 0 || nodeIndex >= static_cast<int>(global.size())) continue;
                const std::array<float, 16> jointMatrix =
                    Multiply(global[static_cast<std::size_t>(nodeIndex)],
                             skin->inverseBindMatrices[static_cast<std::size_t>(jointSlot)]);
                const GltfMeshPoint p = TransformPoint(jointMatrix, vertex.position);
                blended.x += p.x * weight;
                blended.y += p.y * weight;
                blended.z += p.z * weight;
                totalWeight += weight;
            }
            if (totalWeight > 0.00001F) return blended;
        }
        return TransformPoint(meshMatrix, vertex.position);
    };

    out.reserve(mesh.indices.size());
    for (unsigned int index : mesh.indices) out.push_back(vertexPosition(index));
    return out.size() >= 3;
}
