#pragma once
// ============================================================================
//  SwampU — wspolne formaty wierzcholkow (CPU -> GX2).
// ============================================================================
#include <cstdint>
#include <vector>

namespace swampu
{

// Interleaved vertex sceny 3D: pozycja, normalna, kolor RGB, UV.
struct SceneVertex
{
   float px, py, pz;
   float nx, ny, nz;
   float r, g, b;
   float u, v;
};
static_assert(sizeof(SceneVertex) == 44, "SceneVertex musi miec 44 bajty");

struct Mesh3D
{
   std::vector<SceneVertex> vertices;
   std::vector<uint16_t> indices;

   bool empty() const { return vertices.empty() || indices.empty(); }
   uint32_t indexCount() const { return static_cast<uint32_t>(indices.size()); }
};

// Wierzcholek UI 2D GamePada: pozycja NDC + kolor RGBA.
struct UIVertex
{
   float x, y;
   float r, g, b, a;
};
static_assert(sizeof(UIVertex) == 24, "UIVertex musi miec 24 bajty");

inline SceneVertex makeSceneVertex(const float *p, const float *n, const float *c, float u = 0.0f, float v = 0.0f)
{
   return SceneVertex{p[0], p[1], p[2], n[0], n[1], n[2], c[0], c[1], c[2], u, v};
}

} // namespace swampu
