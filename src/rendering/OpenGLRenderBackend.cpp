#include "rendering/OpenGLRenderBackend.hpp"

#if defined(ENGINE_USE_SDL3)
#include <SDL3/SDL.h>
#define ENGINE_RENDERER_HAS_SDL 1
#define ENGINE_RENDERER_SDL_VER 3
#elif defined(ENGINE_USE_SDL2)
#include <SDL2/SDL.h>
#define ENGINE_RENDERER_HAS_SDL 1
#define ENGINE_RENDERER_SDL_VER 2
#elif __has_include(<SDL3/SDL.h>)
#include <SDL3/SDL.h>
#define ENGINE_RENDERER_HAS_SDL 1
#define ENGINE_RENDERER_SDL_VER 3
#elif __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#define ENGINE_RENDERER_HAS_SDL 1
#define ENGINE_RENDERER_SDL_VER 2
#else
#define ENGINE_RENDERER_HAS_SDL 0
#endif

#if ENGINE_RENDERER_HAS_SDL
#include "rendering/BitmapFont.hpp"
#include "rendering/GltfMeshLoader.hpp"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#endif

#if defined(__APPLE__)
#include <OpenGL/gl3.h>
#else
#include <GL/gl.h>
#endif

#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#if !defined(APIENTRY)
#define APIENTRY
#endif

#if !defined(GL_ARRAY_BUFFER)
#define GL_ARRAY_BUFFER 0x8892
#endif
#if !defined(GL_STATIC_DRAW)
#define GL_STATIC_DRAW 0x88E4
#endif
#if !defined(GL_VERTEX_SHADER)
#define GL_VERTEX_SHADER 0x8B31
#endif
#if !defined(GL_FRAGMENT_SHADER)
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#if !defined(GL_COMPILE_STATUS)
#define GL_COMPILE_STATUS 0x8B81
#endif
#if !defined(GL_LINK_STATUS)
#define GL_LINK_STATUS 0x8B82
#endif

namespace {
using GLchar = char;
using GLsizeiptr = ptrdiff_t;

using GlCreateShader = GLuint(APIENTRY*)(GLenum);
using GlShaderSource = void(APIENTRY*)(GLuint, GLsizei, const GLchar* const*, const GLint*);
using GlCompileShader = void(APIENTRY*)(GLuint);
using GlGetShaderiv = void(APIENTRY*)(GLuint, GLenum, GLint*);
using GlDeleteShader = void(APIENTRY*)(GLuint);
using GlCreateProgram = GLuint(APIENTRY*)();
using GlAttachShader = void(APIENTRY*)(GLuint, GLuint);
using GlLinkProgram = void(APIENTRY*)(GLuint);
using GlGetProgramiv = void(APIENTRY*)(GLuint, GLenum, GLint*);
using GlDeleteProgram = void(APIENTRY*)(GLuint);
using GlUseProgram = void(APIENTRY*)(GLuint);
using GlGenBuffers = void(APIENTRY*)(GLsizei, GLuint*);
using GlBindBuffer = void(APIENTRY*)(GLenum, GLuint);
using GlBufferData = void(APIENTRY*)(GLenum, GLsizeiptr, const void*, GLenum);
using GlDeleteBuffers = void(APIENTRY*)(GLsizei, const GLuint*);
using GlGenVertexArrays = void(APIENTRY*)(GLsizei, GLuint*);
using GlBindVertexArray = void(APIENTRY*)(GLuint);
using GlDeleteVertexArrays = void(APIENTRY*)(GLsizei, const GLuint*);
using GlEnableVertexAttribArray = void(APIENTRY*)(GLuint);
using GlVertexAttribPointer = void(APIENTRY*)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
using GlGetUniformLocation = GLint(APIENTRY*)(GLuint, const GLchar*);
using GlUniformMatrix4fv = void(APIENTRY*)(GLint, GLsizei, GLboolean, const GLfloat*);
using GlUniform1f = void(APIENTRY*)(GLint, GLfloat);

struct GlApi {
    GlCreateShader CreateShader = nullptr;
    GlShaderSource ShaderSource = nullptr;
    GlCompileShader CompileShader = nullptr;
    GlGetShaderiv GetShaderiv = nullptr;
    GlDeleteShader DeleteShader = nullptr;
    GlCreateProgram CreateProgram = nullptr;
    GlAttachShader AttachShader = nullptr;
    GlLinkProgram LinkProgram = nullptr;
    GlGetProgramiv GetProgramiv = nullptr;
    GlDeleteProgram DeleteProgram = nullptr;
    GlUseProgram UseProgram = nullptr;
    GlGenBuffers GenBuffers = nullptr;
    GlBindBuffer BindBuffer = nullptr;
    GlBufferData BufferData = nullptr;
    GlDeleteBuffers DeleteBuffers = nullptr;
    GlGenVertexArrays GenVertexArrays = nullptr;
    GlBindVertexArray BindVertexArray = nullptr;
    GlDeleteVertexArrays DeleteVertexArrays = nullptr;
    GlEnableVertexAttribArray EnableVertexAttribArray = nullptr;
    GlVertexAttribPointer VertexAttribPointer = nullptr;
    GlGetUniformLocation GetUniformLocation = nullptr;
    GlUniformMatrix4fv UniformMatrix4fv = nullptr;
    GlUniform1f Uniform1f = nullptr;
};

template <typename T>
T LoadProc(const char* name) {
    return reinterpret_cast<T>(SDL_GL_GetProcAddress(name));
}

bool LoadGlApi(GlApi& gl) {
    gl.CreateShader = LoadProc<GlCreateShader>("glCreateShader");
    gl.ShaderSource = LoadProc<GlShaderSource>("glShaderSource");
    gl.CompileShader = LoadProc<GlCompileShader>("glCompileShader");
    gl.GetShaderiv = LoadProc<GlGetShaderiv>("glGetShaderiv");
    gl.DeleteShader = LoadProc<GlDeleteShader>("glDeleteShader");
    gl.CreateProgram = LoadProc<GlCreateProgram>("glCreateProgram");
    gl.AttachShader = LoadProc<GlAttachShader>("glAttachShader");
    gl.LinkProgram = LoadProc<GlLinkProgram>("glLinkProgram");
    gl.GetProgramiv = LoadProc<GlGetProgramiv>("glGetProgramiv");
    gl.DeleteProgram = LoadProc<GlDeleteProgram>("glDeleteProgram");
    gl.UseProgram = LoadProc<GlUseProgram>("glUseProgram");
    gl.GenBuffers = LoadProc<GlGenBuffers>("glGenBuffers");
    gl.BindBuffer = LoadProc<GlBindBuffer>("glBindBuffer");
    gl.BufferData = LoadProc<GlBufferData>("glBufferData");
    gl.DeleteBuffers = LoadProc<GlDeleteBuffers>("glDeleteBuffers");
    gl.GenVertexArrays = LoadProc<GlGenVertexArrays>("glGenVertexArrays");
    gl.BindVertexArray = LoadProc<GlBindVertexArray>("glBindVertexArray");
    gl.DeleteVertexArrays = LoadProc<GlDeleteVertexArrays>("glDeleteVertexArrays");
    gl.EnableVertexAttribArray = LoadProc<GlEnableVertexAttribArray>("glEnableVertexAttribArray");
    gl.VertexAttribPointer = LoadProc<GlVertexAttribPointer>("glVertexAttribPointer");
    gl.GetUniformLocation = LoadProc<GlGetUniformLocation>("glGetUniformLocation");
    gl.UniformMatrix4fv = LoadProc<GlUniformMatrix4fv>("glUniformMatrix4fv");
    gl.Uniform1f = LoadProc<GlUniform1f>("glUniform1f");
    return gl.CreateShader && gl.ShaderSource && gl.CompileShader && gl.GetShaderiv && gl.DeleteShader &&
           gl.CreateProgram && gl.AttachShader && gl.LinkProgram && gl.GetProgramiv && gl.DeleteProgram &&
           gl.UseProgram && gl.GenBuffers && gl.BindBuffer && gl.BufferData && gl.DeleteBuffers &&
           gl.GenVertexArrays && gl.BindVertexArray && gl.DeleteVertexArrays && gl.EnableVertexAttribArray &&
           gl.VertexAttribPointer && gl.GetUniformLocation && gl.UniformMatrix4fv && gl.Uniform1f;
}

struct Vertex {
    float x;
    float y;
    float z;
    float r;
    float g;
    float b;
};

struct Vec3 {
    float x;
    float y;
    float z;
};

struct Mat4 {
    float m[16]{};
};

constexpr const char* kVertexShader = R"(
#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;
uniform mat4 uMvp;
uniform float uAmbient;
uniform float uHighlight;
out vec3 vColor;
out float vDepth;
void main() {
    gl_Position = uMvp * vec4(position, 1.0);
    vColor = clamp(color * (uAmbient + 0.65) + vec3(uHighlight), 0.0, 1.0);
    vDepth = gl_Position.z;
}
)";

constexpr const char* kFragmentShader = R"(
#version 330 core
in vec3 vColor;
in float vDepth;
uniform float uFogStart;
uniform float uFogEnd;
out vec4 fragColor;
void main() {
    float fog = clamp((vDepth - uFogStart) / max(0.01, uFogEnd - uFogStart), 0.0, 1.0);
    vec3 fogColor = vec3(0.55, 0.64, 0.68);
    fragColor = vec4(mix(vColor, fogColor, fog * 0.45), 1.0);
}
)";

float Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

Vec3 Cross(Vec3 a, Vec3 b) {
    return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vec3 Normalize(Vec3 v) {
    const float len = std::sqrt(std::max(0.000001F, Dot(v, v)));
    return Vec3{v.x / len, v.y / len, v.z / len};
}

Mat4 Multiply(const Mat4& a, const Mat4& b) {
    Mat4 out{};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            out.m[col * 4 + row] = a.m[0 * 4 + row] * b.m[col * 4 + 0] + a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                                   a.m[2 * 4 + row] * b.m[col * 4 + 2] + a.m[3 * 4 + row] * b.m[col * 4 + 3];
        }
    }
    return out;
}

Mat4 Perspective(float fovDeg, float aspect, float nearPlane, float farPlane) {
    const float f = 1.0F / std::tan((fovDeg * 3.14159265F / 180.0F) * 0.5F);
    Mat4 out{};
    out.m[0] = f / aspect;
    out.m[5] = f;
    out.m[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
    out.m[11] = -1.0F;
    out.m[14] = (2.0F * farPlane * nearPlane) / (nearPlane - farPlane);
    return out;
}

Mat4 LookToRH(Vec3 eye, Vec3 forward, Vec3 up) {
    const Vec3 f = Normalize(forward);
    const Vec3 s = Normalize(Cross(f, up));
    const Vec3 u = Cross(s, f);
    Mat4 out{};
    out.m[0] = s.x;
    out.m[4] = s.y;
    out.m[8] = s.z;
    out.m[1] = u.x;
    out.m[5] = u.y;
    out.m[9] = u.z;
    out.m[2] = -f.x;
    out.m[6] = -f.y;
    out.m[10] = -f.z;
    out.m[12] = -Dot(s, eye);
    out.m[13] = -Dot(u, eye);
    out.m[14] = Dot(f, eye);
    out.m[15] = 1.0F;
    return out;
}

Mat4 Identity() {
    Mat4 out{};
    out.m[0] = 1.0F;
    out.m[5] = 1.0F;
    out.m[10] = 1.0F;
    out.m[15] = 1.0F;
    return out;
}

Vec3 ColorForItem(const SceneRenderItem& item, bool captureMode) {
    if (item.highlighted) return Vec3{1.0F, 0.86F, 0.28F};
    switch (item.kind) {
        case EntityKind::Enemy:
            return Vec3{0.72F, 0.16F, 0.18F};
        case EntityKind::Terminal:
            return Vec3{0.16F, 0.48F, 0.95F};
        case EntityKind::Parcel:
            return captureMode ? Vec3{0.92F, 0.68F, 0.18F} : Vec3{0.82F, 0.48F, 0.16F};
        case EntityKind::PlayerStructure:
            return Vec3{0.14F, 0.68F, 0.42F};
        case EntityKind::DiningTable:
            return Vec3{0.48F, 0.28F, 0.14F};
        case EntityKind::PortableProp:
            return Vec3{0.72F, 0.78F, 0.82F};
        case EntityKind::Cover:
            return Vec3{0.34F, 0.36F, 0.35F};
        default:
            return Vec3{0.54F, 0.58F, 0.62F};
    }
}

bool SameText(const char* a, const char* b) { return a != nullptr && b != nullptr && std::strcmp(a, b) == 0; }

bool HasText(const char* value) { return value != nullptr && value[0] != '\0'; }

LoadedGltfMesh* CachedMesh(const char* sourcePath) {
    if (!HasText(sourcePath)) return nullptr;
    static std::unordered_map<std::string, LoadedGltfMesh> cache;
    const std::string key{sourcePath};
    if (const auto it = cache.find(key); it != cache.end()) return &it->second;

    LoadedGltfMesh mesh{};
    if (!GltfMeshLoader::LoadGlb(sourcePath, mesh)) return nullptr;
    const auto inserted = cache.emplace(key, std::move(mesh));
    return &inserted.first->second;
}

Vec3 MeshColor(const LoadedGltfMesh& mesh, const SceneRenderItem& item, bool captureMode) {
    Vec3 color{mesh.baseColorR, mesh.baseColorG, mesh.baseColorB};
    if (captureMode) {
        color.x = std::min(1.0F, color.x * 1.16F);
        color.y = std::min(1.0F, color.y * 1.16F);
        color.z = std::min(1.0F, color.z * 1.16F);
    }
    if (item.highlighted) {
        color.x = color.x * 0.35F + 1.0F * 0.65F;
        color.y = color.y * 0.35F + 0.86F * 0.65F;
        color.z = color.z * 0.35F + 0.24F * 0.65F;
    }
    return color;
}

void AppendBoxPrimitive(std::vector<Vertex>& vertices, float x, float y, float z, float hw, float h, float hd, Vec3 color) {
    hw = std::max(0.025F, hw);
    h = std::max(0.025F, h);
    hd = std::max(0.025F, hd);
    const std::array<Vec3, 8> p = {
        Vec3{x - hw, y, z - hd}, Vec3{x + hw, y, z - hd}, Vec3{x + hw, y + h, z - hd}, Vec3{x - hw, y + h, z - hd},
        Vec3{x - hw, y, z + hd}, Vec3{x + hw, y, z + hd}, Vec3{x + hw, y + h, z + hd}, Vec3{x - hw, y + h, z + hd},
    };
    static constexpr int faces[][6] = {
        {0, 2, 1, 0, 3, 2}, {5, 6, 7, 5, 7, 4}, {4, 7, 3, 4, 3, 0},
        {1, 2, 6, 1, 6, 5}, {3, 7, 6, 3, 6, 2}, {4, 0, 1, 4, 1, 5},
    };
    for (const auto& face : faces) {
        for (int index : face) {
            const float shade = index == 2 || index == 3 || index == 6 || index == 7 ? 1.0F : 0.78F;
            vertices.push_back(Vertex{p[index].x, p[index].y, p[index].z, color.x * shade, color.y * shade, color.z * shade});
        }
    }
}

void AppendBox(std::vector<Vertex>& vertices, const SceneRenderItem& item, bool captureMode) {
    AppendBoxPrimitive(vertices, item.transform.x, item.transform.y, -item.transform.z, std::max(0.08F, item.halfWidth),
                       std::max(0.08F, item.height), std::max(0.08F, item.depth * 0.5F), ColorForItem(item, captureMode));
}

bool AppendLoadedMesh(std::vector<Vertex>& vertices, const SceneRenderItem& item, bool captureMode) {
    LoadedGltfMesh* mesh = CachedMesh(item.asset.sourcePath);
    if (mesh == nullptr || !mesh->HasTriangles()) return false;

    std::vector<GltfMeshPoint> points;
    if (!GltfMeshLoader::BuildTrianglePositions(*mesh, item.animation.timeSeconds, points) || points.size() < 3) return false;

    const float srcHalfX = std::max(0.0001F, (mesh->max.x - mesh->min.x) * 0.5F);
    const float srcHeight = std::max(0.0001F, mesh->max.y - mesh->min.y);
    const float srcHalfZ = std::max(0.0001F, (mesh->max.z - mesh->min.z) * 0.5F);
    const float srcCenterX = (mesh->max.x + mesh->min.x) * 0.5F;
    const float srcCenterZ = (mesh->max.z + mesh->min.z) * 0.5F;
    const float dstHalfX = std::max(0.08F, item.halfWidth);
    const float dstHeight = std::max(0.08F, item.height);
    const float dstHalfZ = std::max(0.04F, item.depth * 0.5F);
    const Vec3 baseColor = MeshColor(*mesh, item, captureMode);
    const Vec3 light = Normalize(Vec3{-0.35F, 0.80F, -0.42F});

    auto convert = [&](GltfMeshPoint p) {
        const float x = item.transform.x + ((p.x - srcCenterX) / srcHalfX) * dstHalfX;
        const float y = item.transform.y + ((p.y - mesh->min.y) / srcHeight) * dstHeight;
        const float z = -item.transform.z - ((p.z - srcCenterZ) / srcHalfZ) * dstHalfZ;
        return Vec3{x, y, z};
    };

    for (std::size_t i = 0; i + 2 < points.size(); i += 3) {
        const Vec3 a = convert(points[i]);
        const Vec3 b = convert(points[i + 1]);
        const Vec3 c = convert(points[i + 2]);
        const Vec3 ab{b.x - a.x, b.y - a.y, b.z - a.z};
        const Vec3 ac{c.x - a.x, c.y - a.y, c.z - a.z};
        const Vec3 normal = Normalize(Cross(ab, ac));
        const float shade = 0.44F + 0.56F * std::max(0.0F, Dot(normal, light));
        const Vec3 color{baseColor.x * shade, baseColor.y * shade, baseColor.z * shade};
        vertices.push_back(Vertex{a.x, a.y, a.z, color.x, color.y, color.z});
        vertices.push_back(Vertex{b.x, b.y, b.z, color.x, color.y, color.z});
        vertices.push_back(Vertex{c.x, c.y, c.z, color.x, color.y, color.z});
    }
    return true;
}

void AppendEnemy(std::vector<Vertex>& vertices, const SceneRenderItem& item, bool captureMode) {
    const float x = item.transform.x;
    const float z = -item.transform.z;
    const float h = std::max(1.2F, item.height);
    const float hw = std::max(0.22F, item.halfWidth);
    const float hd = std::max(0.12F, item.depth * 0.5F);
    const bool dead = SameText(item.animation.clip, "death");
    const Vec3 enemyRed = item.highlighted ? Vec3{1.0F, 0.86F, 0.24F}
                                           : (captureMode ? Vec3{0.92F, 0.24F, 0.18F} : Vec3{0.72F, 0.14F, 0.16F});
    const Vec3 armor{0.16F, 0.18F, 0.21F};
    const Vec3 visor{1.0F, 0.72F, 0.18F};

    if (dead) {
        AppendBoxPrimitive(vertices, x, 0.04F, z, h * 0.36F, 0.10F, hw * 0.72F, enemyRed);
        AppendBoxPrimitive(vertices, x + h * 0.44F, 0.08F, z, hw * 0.32F, 0.16F, hw * 0.32F, armor);
        return;
    }

    const float phase = item.animation.timeSeconds * 7.0F + item.transform.x * 0.8F;
    const float step = item.animation.looping ? std::sin(phase) : 0.0F;
    const float bob = item.animation.looping ? std::abs(step) * 0.045F : 0.0F;
    const float baseY = item.transform.y + bob;
    const float legH = h * 0.43F;
    const float torsoH = h * 0.38F;
    const float headH = h * 0.15F;
    const float torsoY = baseY + legH;
    const float headY = torsoY + torsoH;
    const float limbSwing = step * 0.09F;

    AppendBoxPrimitive(vertices, x, torsoY, z, hw * 0.58F, torsoH, hd * 0.72F, enemyRed);
    AppendBoxPrimitive(vertices, x, torsoY + torsoH * 0.48F, z + hd * 0.78F, hw * 0.45F, torsoH * 0.22F, hd * 0.16F, visor);
    AppendBoxPrimitive(vertices, x, headY, z, hw * 0.38F, headH, hd * 0.58F, armor);
    AppendBoxPrimitive(vertices, x, headY + headH * 0.42F, z + hd * 0.62F, hw * 0.30F, headH * 0.22F, hd * 0.12F, visor);

    AppendBoxPrimitive(vertices, x - hw * 0.28F, baseY, z + limbSwing, hw * 0.13F, legH, hd * 0.28F, armor);
    AppendBoxPrimitive(vertices, x + hw * 0.28F, baseY, z - limbSwing, hw * 0.13F, legH, hd * 0.28F, armor);
    AppendBoxPrimitive(vertices, x - hw * 0.78F, torsoY + torsoH * 0.10F, z - limbSwing, hw * 0.12F, torsoH * 0.82F, hd * 0.22F,
                       enemyRed);
    AppendBoxPrimitive(vertices, x + hw * 0.78F, torsoY + torsoH * 0.10F, z + limbSwing, hw * 0.12F, torsoH * 0.82F, hd * 0.22F,
                       enemyRed);
}

void AppendSceneItem(std::vector<Vertex>& vertices, const SceneRenderItem& item, bool captureMode) {
    if (AppendLoadedMesh(vertices, item, captureMode)) {
        return;
    }
    if (item.kind == EntityKind::Enemy) {
        AppendEnemy(vertices, item, captureMode);
        return;
    }
    AppendBox(vertices, item, captureMode);
}

void AppendGround(std::vector<Vertex>& vertices, bool captureMode) {
    // Checkered plaza tiles across the arena footprint give a readable ground plane
    // and a sense of scale. Render-space Z is the negated world Z.
    const float y = 0.0F;
    const float minX = -42.0F;
    const float maxX = 42.0F;
    const float minZ = -22.0F;  // world Z
    const float maxZ = 54.0F;
    const int tiles = 14;
    const float stepX = (maxX - minX) / static_cast<float>(tiles);
    const float stepZ = (maxZ - minZ) / static_cast<float>(tiles);
    for (int ix = 0; ix < tiles; ++ix) {
        for (int iz = 0; iz < tiles; ++iz) {
            const float x0 = minX + static_cast<float>(ix) * stepX;
            const float x1 = x0 + stepX;
            const float rz0 = -(minZ + static_cast<float>(iz) * stepZ);
            const float rz1 = -(minZ + static_cast<float>(iz + 1) * stepZ);
            const float base = (((ix + iz) & 1) == 0 ? 0.16F : 0.12F) + (captureMode ? 0.06F : 0.0F);
            const float r = base;
            const float g = base * 1.12F;
            const float b = base * 1.08F;
            vertices.push_back(Vertex{x0, y, rz0, r, g, b});
            vertices.push_back(Vertex{x1, y, rz0, r, g, b});
            vertices.push_back(Vertex{x1, y, rz1, r, g, b});
            vertices.push_back(Vertex{x0, y, rz0, r, g, b});
            vertices.push_back(Vertex{x1, y, rz1, r, g, b});
            vertices.push_back(Vertex{x0, y, rz1, r, g, b});
        }
    }
}

void AppendRect(std::vector<Vertex>& vertices, float x0, float y0, float x1, float y1, Vec3 color) {
    vertices.push_back(Vertex{x0, y0, 0.0F, color.x, color.y, color.z});
    vertices.push_back(Vertex{x1, y0, 0.0F, color.x, color.y, color.z});
    vertices.push_back(Vertex{x1, y1, 0.0F, color.x, color.y, color.z});
    vertices.push_back(Vertex{x0, y0, 0.0F, color.x, color.y, color.z});
    vertices.push_back(Vertex{x1, y1, 0.0F, color.x, color.y, color.z});
    vertices.push_back(Vertex{x0, y1, 0.0F, color.x, color.y, color.z});
}

void AppendReticle(std::vector<Vertex>& vertices, float flash) {
    const Vec3 white{0.92F, 0.96F, 0.92F};
    const Vec3 hot{1.0F, 0.76F, 0.22F};
    const Vec3 color{white.x + (hot.x - white.x) * flash, white.y + (hot.y - white.y) * flash,
                     white.z + (hot.z - white.z) * flash};
    constexpr float gap = 0.012F;
    constexpr float len = 0.055F;
    constexpr float thick = 0.004F;
    AppendRect(vertices, -gap - len, -thick, -gap, thick, color);
    AppendRect(vertices, gap, -thick, gap + len, thick, color);
    AppendRect(vertices, -thick, gap, thick, gap + len, color);
    AppendRect(vertices, -thick, -gap - len, thick, -gap, color);

    if (flash > 0.0F) {
        const float s = 0.035F + flash * 0.025F;
        AppendRect(vertices, -s, -0.72F - s, s, -0.72F + s, hot);
    }
}

// Draw `text` with the 5x7 bitmap font. (x, y) is the top-left in NDC; cw/ch are
// the NDC size of one font pixel (cw is usually aspect-corrected so glyphs read square).
void AppendText(std::vector<Vertex>& v, float x, float y, float cw, float ch, const char* text, Vec3 color) {
    std::vector<BitmapFont::Pixel> pixels;
    BitmapFont::Layout(pixels, text);
    for (const BitmapFont::Pixel& p : pixels) {
        const float x0 = x + static_cast<float>(p.col) * cw;
        const float top = y - static_cast<float>(p.row) * ch;
        AppendRect(v, x0, top - ch, x0 + cw, top, color);
    }
}

void AppendTextCentered(std::vector<Vertex>& v, float centerX, float y, float cw, float ch, const char* text, Vec3 color) {
    const float width = static_cast<float>(BitmapFont::StringWidth(text)) * cw;
    AppendText(v, centerX - width * 0.5F, y, cw, ch, text, color);
}

void AppendHud(std::vector<Vertex>& v, const SceneRenderPacket& packet) {
    const float ax = packet.aspectRatio > 0.01F ? (1.0F / packet.aspectRatio) : 0.56F;  // square-ish x scale
    const float fp = 0.013F;       // base font-pixel height in NDC
    const float cw = fp * ax;      // aspect-corrected font-pixel width
    const float ch = fp;

    // Title screen (pre-run): dim band + title + prompt, nothing else.
    if (packet.titleScreen) {
        AppendRect(v, -1.0F, -0.34F, 1.0F, 0.34F, Vec3{0.05F, 0.06F, 0.09F});
        AppendTextCentered(v, 0.0F, 0.20F, cw * 2.4F, ch * 2.4F, "HOLD THE BLOCK", Vec3{0.95F, 0.86F, 0.40F});
        AppendTextCentered(v, 0.0F, -0.06F, cw, ch, "PRESS FIRE TO START", Vec3{0.85F, 0.90F, 0.92F});
        return;
    }

    // Health bar (top-left) with HP label.
    const float hx0 = -0.96F;
    const float hx1 = -0.52F;
    const float hy0 = 0.86F;
    const float hy1 = 0.93F;
    AppendRect(v, hx0, hy0, hx1, hy1, Vec3{0.16F, 0.05F, 0.06F});
    const float frac =
        packet.playerMaxHealth > 0.0F ? std::clamp(packet.playerHealth / packet.playerMaxHealth, 0.0F, 1.0F) : 0.0F;
    const Vec3 fill = frac > 0.5F ? Vec3{0.26F, 0.82F, 0.34F}
                                  : (frac > 0.25F ? Vec3{0.92F, 0.78F, 0.22F} : Vec3{0.92F, 0.26F, 0.22F});
    if (frac > 0.0F) AppendRect(v, hx0, hy0, hx0 + (hx1 - hx0) * frac, hy1, fill);
    AppendText(v, hx1 + 0.02F, hy1 - 0.005F, cw, ch, "HP", Vec3{0.85F, 0.88F, 0.9F});

    // Wave label + pips.
    AppendText(v, hx0, 0.845F, cw, ch, "WAVE", Vec3{0.85F, 0.88F, 0.9F});
    const float pipY = 0.79F;
    const float pipH = 0.05F;
    const float pipW = 0.022F;
    const float pipGap = 0.012F;
    for (int i = 0; i < packet.totalWaves; ++i) {
        const float px = hx0 + static_cast<float>(i) * (pipW + pipGap);
        const bool done = i < packet.wave;
        AppendRect(v, px, pipY, px + pipW, pipY + pipH, done ? Vec3{0.96F, 0.72F, 0.22F} : Vec3{0.22F, 0.23F, 0.27F});
    }

    // Readouts (top-right): kills and build credits.
    const std::string kills = "KILLS " + std::to_string(packet.score);
    const std::string creds = "CREDITS " + std::to_string(packet.buildCredits);
    AppendText(v, 0.52F, 0.93F, cw, ch, kills.c_str(), Vec3{0.90F, 0.95F, 0.92F});
    AppendText(v, 0.52F, 0.85F, cw, ch, creds.c_str(), Vec3{0.96F, 0.82F, 0.32F});

    // Build-window countdown (top-center) during the breather between waves.
    if (packet.buildWindowFraction > 0.0F) {
        AppendRect(v, -0.16F, 0.905F, 0.16F, 0.92F, Vec3{0.18F, 0.18F, 0.22F});
        AppendRect(v, -0.16F, 0.905F, -0.16F + 0.32F * packet.buildWindowFraction, 0.92F, Vec3{0.32F, 0.72F, 0.96F});
        AppendTextCentered(v, 0.0F, 0.89F, cw, ch, "BUILD", Vec3{0.6F, 0.85F, 0.98F});
    }

    // Hit marker: brief ticks around the reticle when a shot lands.
    if (packet.hitMarker > 0.0F) {
        const float m = std::clamp(packet.hitMarker, 0.0F, 1.0F);
        const Vec3 hc{1.0F, 0.95F, 0.55F};
        const float g = 0.028F;
        const float len = 0.022F * (0.5F + m);
        const float th = 0.006F;
        AppendRect(v, -(g + len) * ax, g, -g * ax, g + th, hc);
        AppendRect(v, g * ax, g, (g + len) * ax, g + th, hc);
        AppendRect(v, -(g + len) * ax, -g - th, -g * ax, -g, hc);
        AppendRect(v, g * ax, -g - th, (g + len) * ax, -g, hc);
    }

    // Low-health danger border (steady) below a quarter health.
    if (frac > 0.0F && frac < 0.25F) {
        const float t = 0.018F;
        const Vec3 dark{0.5F, 0.08F, 0.08F};
        AppendRect(v, -1.0F, 1.0F - t, 1.0F, 1.0F, dark);
        AppendRect(v, -1.0F, -1.0F, 1.0F, -1.0F + t, dark);
    }

    // Damage flash: red edge bars that thicken with recent damage.
    if (packet.damageFlash > 0.0F) {
        const float d = std::clamp(packet.damageFlash, 0.0F, 1.0F);
        const float t = 0.07F * d;
        const Vec3 red{0.78F, 0.12F, 0.12F};
        AppendRect(v, -1.0F, 1.0F - t, 1.0F, 1.0F, red);
        AppendRect(v, -1.0F, -1.0F, 1.0F, -1.0F + t, red);
        AppendRect(v, -1.0F, -1.0F, -1.0F + t * 0.6F, 1.0F, red);
        AppendRect(v, 1.0F - t * 0.6F, -1.0F, 1.0F, 1.0F, red);
    }

    // End-of-run banner with result text and score.
    if (packet.sessionPhase == 1 || packet.sessionPhase == 2) {
        const bool won = packet.sessionPhase == 1;
        AppendRect(v, -1.0F, -0.16F, 1.0F, 0.16F, won ? Vec3{0.12F, 0.40F, 0.22F} : Vec3{0.40F, 0.12F, 0.12F});
        AppendTextCentered(v, 0.0F, 0.11F, cw * 2.2F, ch * 2.2F, won ? "BLOCK HELD" : "OVERRUN",
                           won ? Vec3{0.72F, 0.98F, 0.80F} : Vec3{0.98F, 0.72F, 0.72F});
        const std::string score = "WAVE " + std::to_string(packet.wave) + "   KILLS " + std::to_string(packet.score);
        AppendTextCentered(v, 0.0F, -0.02F, cw, ch, score.c_str(), Vec3{0.92F, 0.94F, 0.92F});
        AppendTextCentered(v, 0.0F, -0.10F, cw, ch, "PRESS T TO RESTART", Vec3{0.85F, 0.88F, 0.90F});
    }
}

GLuint CompileShader(const GlApi& gl, GLenum type, const char* source) {
    const GLuint shader = gl.CreateShader(type);
    gl.ShaderSource(shader, 1, &source, nullptr);
    gl.CompileShader(shader);
    GLint ok = 0;
    gl.GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok == 0) {
        gl.DeleteShader(shader);
        return 0;
    }
    return shader;
}
}  // namespace

struct OpenGLRenderBackend::Impl {
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
    GlApi gl{};
    GLuint program = 0;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLint mvpLocation = -1;
    GLint ambientLocation = -1;
    GLint highlightLocation = -1;
    GLint fogStartLocation = -1;
    GLint fogEndLocation = -1;
};
#endif

bool OpenGLRenderBackend::Init() { return false; }

bool OpenGLRenderBackend::InitForWindow(SDL_Window* window, int width, int height) {
#if ENGINE_RENDERER_HAS_SDL
    if (!window) return false;
    impl_ = new Impl{};
    impl_->window = window;
    width_ = std::max(1, width);
    height_ = std::max(1, height);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    impl_->context = SDL_GL_CreateContext(window);
    if (!impl_->context || SDL_GL_MakeCurrent(window, impl_->context) != 0 || !LoadGlApi(impl_->gl)) {
        Shutdown();
        return false;
    }

    SDL_GL_SetSwapInterval(1);

    const GLuint vs = CompileShader(impl_->gl, GL_VERTEX_SHADER, kVertexShader);
    const GLuint fs = CompileShader(impl_->gl, GL_FRAGMENT_SHADER, kFragmentShader);
    if (vs == 0 || fs == 0) {
        if (vs != 0) impl_->gl.DeleteShader(vs);
        if (fs != 0) impl_->gl.DeleteShader(fs);
        Shutdown();
        return false;
    }

    impl_->program = impl_->gl.CreateProgram();
    impl_->gl.AttachShader(impl_->program, vs);
    impl_->gl.AttachShader(impl_->program, fs);
    impl_->gl.LinkProgram(impl_->program);
    impl_->gl.DeleteShader(vs);
    impl_->gl.DeleteShader(fs);

    GLint linked = 0;
    impl_->gl.GetProgramiv(impl_->program, GL_LINK_STATUS, &linked);
    if (linked == 0) {
        Shutdown();
        return false;
    }

    impl_->mvpLocation = impl_->gl.GetUniformLocation(impl_->program, "uMvp");
    impl_->ambientLocation = impl_->gl.GetUniformLocation(impl_->program, "uAmbient");
    impl_->highlightLocation = impl_->gl.GetUniformLocation(impl_->program, "uHighlight");
    impl_->fogStartLocation = impl_->gl.GetUniformLocation(impl_->program, "uFogStart");
    impl_->fogEndLocation = impl_->gl.GetUniformLocation(impl_->program, "uFogEnd");

    impl_->gl.GenVertexArrays(1, &impl_->vao);
    impl_->gl.GenBuffers(1, &impl_->vbo);
    impl_->gl.BindVertexArray(impl_->vao);
    impl_->gl.BindBuffer(GL_ARRAY_BUFFER, impl_->vbo);
    impl_->gl.EnableVertexAttribArray(0);
    impl_->gl.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(0));
    impl_->gl.EnableVertexAttribArray(1);
    impl_->gl.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(sizeof(float) * 3));

    glEnable(GL_DEPTH_TEST);
    initialized_ = true;
    hasContext_ = true;
    framesRendered_ = 0;
    return true;
#else
    (void)window;
    (void)width;
    (void)height;
    return false;
#endif
}

void OpenGLRenderBackend::RenderFrame(const SceneRenderPacket& packet) {
#if ENGINE_RENDERER_HAS_SDL
    if (!initialized_ || !hasContext_) return;

    std::vector<Vertex> vertices;
    vertices.reserve(6 + packet.items.size() * 36 * 8);
    AppendGround(vertices, packet.captureMode);
    for (const auto& item : packet.items) AppendSceneItem(vertices, item, packet.captureMode);

    const float yaw = packet.camera.yawDeg * 3.14159265F / 180.0F;
    const float pitch = (packet.camera.pitchDeg + packet.camera.rollDeg) * 3.14159265F / 180.0F;
    const Vec3 eye{packet.camera.x, packet.camera.y, -packet.camera.z};
    const Vec3 forward{std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    const Mat4 view = LookToRH(eye, forward, Vec3{0.0F, 1.0F, 0.0F});
    const Mat4 proj = Perspective(packet.verticalFovDeg, packet.aspectRatio, packet.nearPlane, packet.farPlane);
    const Mat4 mvp = Multiply(proj, view);

    glViewport(0, 0, width_, height_);
    glEnable(GL_DEPTH_TEST);
    glClearColor(packet.captureMode ? 0.52F : 0.38F, packet.captureMode ? 0.63F : 0.51F,
                 packet.captureMode ? 0.68F : 0.58F, 1.0F);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    impl_->gl.UseProgram(impl_->program);
    impl_->gl.UniformMatrix4fv(impl_->mvpLocation, 1, GL_FALSE, mvp.m);
    impl_->gl.Uniform1f(impl_->ambientLocation, packet.captureMode ? 0.54F : packet.ambientLight);
    impl_->gl.Uniform1f(impl_->highlightLocation, packet.captureMode ? 0.08F : 0.0F);
    impl_->gl.Uniform1f(impl_->fogStartLocation, packet.fogStart);
    impl_->gl.Uniform1f(impl_->fogEndLocation, packet.fogEnd);
    impl_->gl.BindVertexArray(impl_->vao);
    impl_->gl.BindBuffer(GL_ARRAY_BUFFER, impl_->vbo);
    impl_->gl.BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));

    std::vector<Vertex> overlay;
    overlay.reserve(1024);
    AppendReticle(overlay, std::clamp(packet.weaponFlash, 0.0F, 1.0F));
    AppendHud(overlay, packet);
    const Mat4 identity = Identity();
    glDisable(GL_DEPTH_TEST);
    impl_->gl.UniformMatrix4fv(impl_->mvpLocation, 1, GL_FALSE, identity.m);
    impl_->gl.Uniform1f(impl_->ambientLocation, 0.85F);
    impl_->gl.Uniform1f(impl_->highlightLocation, 0.0F);
    impl_->gl.Uniform1f(impl_->fogStartLocation, 1000.0F);
    impl_->gl.Uniform1f(impl_->fogEndLocation, 1001.0F);
    impl_->gl.BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(overlay.size() * sizeof(Vertex)), overlay.data(), GL_STATIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(overlay.size()));
    glEnable(GL_DEPTH_TEST);

    SDL_GL_SwapWindow(impl_->window);
    ++framesRendered_;
#else
    (void)packet;
#endif
}

void OpenGLRenderBackend::Shutdown() {
#if ENGINE_RENDERER_HAS_SDL
    if (impl_) {
        if (impl_->vbo != 0) impl_->gl.DeleteBuffers(1, &impl_->vbo);
        if (impl_->vao != 0) impl_->gl.DeleteVertexArrays(1, &impl_->vao);
        if (impl_->program != 0) impl_->gl.DeleteProgram(impl_->program);
        if (impl_->context) {
#if ENGINE_RENDERER_SDL_VER == 3
            SDL_GL_DestroyContext(impl_->context);
#else
            SDL_GL_DeleteContext(impl_->context);
#endif
        }
        delete impl_;
        impl_ = nullptr;
    }
#endif
    initialized_ = false;
    hasContext_ = false;
}

bool OpenGLRenderBackend::IsInitialized() const { return initialized_; }

bool OpenGLRenderBackend::HasContext() const { return hasContext_; }

int OpenGLRenderBackend::FramesRendered() const { return framesRendered_; }
