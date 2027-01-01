#pragma once
// ============================================================================
//  SwampU — lekki loader Wavefront OBJ (naglowkowy, zero zaleznosci).
//  Obsluguje: v, vt, vn, f (trojkaty i wielokaty, indeksy dodatnie i ujemne,
//  formaty v, v/vt, v//vn, v/vt/vn). Nie obsluguje materialow ani grup.
//  Przeznaczenie: podmiana proceduralnej terenowki na model .obj w ETAPIE 2.
// ============================================================================
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "math.hpp"

namespace swampu
{
namespace obj
{

struct Vertex
{
   Vec3 position;
   Vec3 normal;
   Vec2 uv;
};

struct Mesh
{
   std::vector<Vertex> vertices;
   std::vector<uint32_t> indices;

   bool empty() const { return vertices.empty() || indices.empty(); }
   uint32_t triangleCount() const { return static_cast<uint32_t>(indices.size() / 3); }
};

namespace detail
{
struct VertexKey
{
   int32_t p;
   int32_t t;
   int32_t n;
   bool operator==(const VertexKey &o) const { return p == o.p && t == o.t && n == o.n; }
};

struct VertexKeyHash
{
   size_t operator()(const VertexKey &k) const
   {
      uint64_t h = static_cast<uint32_t>(k.p) * 73856093ull;
      h ^= static_cast<uint32_t>(k.t) * 19349663ull;
      h ^= static_cast<uint32_t>(k.n) * 83492791ull;
      return static_cast<size_t>(h ^ (h >> 32));
   }
};

inline int32_t resolveIndex(int32_t token, size_t count)
{
   if (token > 0) return token - 1;
   if (token < 0) return static_cast<int32_t>(count) + token;
   return -1;
}

inline int32_t parseFaceComponent(const std::string &s, size_t start, size_t end)
{
   if (start >= end) return 0;
   int32_t value = 0;
   for (size_t i = start; i < end; ++i) {
      char c = s[i];
      if (c < '0' || c > '9') return 0;
      value = value * 10 + (c - '0');
   }
   return value;
}

inline void faceToken(const std::string &token, int32_t &v, int32_t &vt, int32_t &vn)
{
   size_t a = token.find('/');
   if (a == std::string::npos) {
      v = parseFaceComponent(token, 0, token.size());
      vt = 0;
      vn = 0;
      return;
   }
   size_t b = token.find('/', a + 1);
   v = parseFaceComponent(token, 0, a);
   if (b == std::string::npos) {
      vt = parseFaceComponent(token, a + 1, token.size());
      vn = 0;
   } else {
      vt = parseFaceComponent(token, a + 1, b);
      vn = parseFaceComponent(token, b + 1, token.size());
   }
}
} // namespace detail

inline Mesh parse(std::istream &in)
{
   std::vector<Vec3> positions;
   std::vector<Vec2> texcoords;
   std::vector<Vec3> normals;
   std::unordered_map<detail::VertexKey, uint32_t, detail::VertexKeyHash> cache;
   Mesh mesh;
   std::string line;

   auto getVertex = [&](int32_t pi, int32_t ti, int32_t ni) -> uint32_t {
      detail::VertexKey key{pi, ti, ni};
      auto it = cache.find(key);
      if (it != cache.end()) return it->second;

      Vertex vtx{};
      if (pi >= 0 && static_cast<size_t>(pi) < positions.size()) vtx.position = positions[static_cast<size_t>(pi)];
      if (ti >= 0 && static_cast<size_t>(ti) < texcoords.size()) vtx.uv = texcoords[static_cast<size_t>(ti)];
      if (ni >= 0 && static_cast<size_t>(ni) < normals.size()) vtx.normal = normals[static_cast<size_t>(ni)];
      uint32_t index = static_cast<uint32_t>(mesh.vertices.size());
      mesh.vertices.push_back(vtx);
      cache.emplace(key, index);
      return index;
   };

   while (std::getline(in, line)) {
      if (line.empty() || line[0] == '#') continue;
      std::istringstream ls(line);
      std::string tag;
      ls >> tag;
      if (tag == "v") {
         Vec3 p;
         if (ls >> p.x >> p.y >> p.z) positions.push_back(p);
      } else if (tag == "vt") {
         Vec2 t;
         if (ls >> t.x >> t.y) texcoords.push_back(t);
      } else if (tag == "vn") {
         Vec3 n;
         if (ls >> n.x >> n.y >> n.z) normals.push_back(n);
      } else if (tag == "f") {
         std::vector<uint32_t> face;
         std::string token;
         while (ls >> token) {
            int32_t v = 0, vt = 0, vn = 0;
            detail::faceToken(token, v, vt, vn);
            int32_t pi = detail::resolveIndex(v, positions.size());
            int32_t ti = detail::resolveIndex(vt, texcoords.size());
            int32_t ni = detail::resolveIndex(vn, normals.size());
            if (pi < 0 || static_cast<size_t>(pi) >= positions.size()) {
               face.clear();
               break;
            }
            if (vt == 0) ti = -1;
            if (vn == 0) ni = -1;
            face.push_back(getVertex(pi, ti, ni));
         }
         // Fan triangulation: (0, i, i+1).
         for (size_t i = 1; i + 1 < face.size(); ++i) {
            mesh.indices.push_back(face[0]);
            mesh.indices.push_back(face[i]);
            mesh.indices.push_back(face[i + 1]);
         }
      }
   }

   // Jesli plik nie zawieral normalnych, policz normalne plaskie.
   bool anyNormal = false;
   for (const Vertex &v : mesh.vertices) {
      if (lengthSq(v.normal) > 0.0f) { anyNormal = true; break; }
   }
   if (!anyNormal && !mesh.indices.empty()) {
      for (Vertex &v : mesh.vertices) v.normal = Vec3{0.0f, 0.0f, 0.0f};
      for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
         Vertex &a = mesh.vertices[mesh.indices[i]];
         Vertex &b = mesh.vertices[mesh.indices[i + 1]];
         Vertex &c = mesh.vertices[mesh.indices[i + 2]];
         Vec3 n = cross(b.position - a.position, c.position - a.position);
         a.normal += n;
         b.normal += n;
         c.normal += n;
      }
      for (Vertex &v : mesh.vertices) v.normal = normalize(v.normal);
   }

   return mesh;
}

inline Mesh load(const std::string &path)
{
   std::ifstream file(path);
   if (!file) return Mesh{};
   return parse(file);
}

} // namespace obj
} // namespace swampu
