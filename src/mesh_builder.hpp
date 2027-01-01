#pragma once
// ============================================================================
//  SwampU — prosty builder siatek proceduralnych (kolorowe trojkaty).
// ============================================================================
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "math.hpp"
#include "vertex.hpp"

namespace swampu
{

struct Color
{
   float r, g, b;
};

class MeshBuilder
{
public:
   MeshBuilder()
   {
      mesh_.vertices.reserve(1024);
      mesh_.indices.reserve(4096);
   }

   void addQuad(const Vec3 &a, const Vec3 &b, const Vec3 &c, const Vec3 &d, const Color &col)
   {
      Vec3 n = cross(b - a, c - a);
      float len = length(n);
      if (len < 1.0e-6f) return;
      n = n / len;
      uint16_t base = static_cast<uint16_t>(mesh_.vertices.size());
      mesh_.vertices.push_back(makeVertex(a, n, col));
      mesh_.vertices.push_back(makeVertex(b, n, col));
      mesh_.vertices.push_back(makeVertex(c, n, col));
      mesh_.vertices.push_back(makeVertex(d, n, col));
      mesh_.indices.push_back(base);
      mesh_.indices.push_back(static_cast<uint16_t>(base + 1));
      mesh_.indices.push_back(static_cast<uint16_t>(base + 2));
      mesh_.indices.push_back(base);
      mesh_.indices.push_back(static_cast<uint16_t>(base + 2));
      mesh_.indices.push_back(static_cast<uint16_t>(base + 3));
   }

   void addTriangle(const Vec3 &a, const Vec3 &b, const Vec3 &c, const Color &col)
   {
      addTriangleUV(a, b, c, col, Vec2{0.0f, 0.0f}, Vec2{0.0f, 0.0f}, Vec2{0.0f, 0.0f});
   }

   void addTriangleUV(const Vec3 &a, const Vec3 &b, const Vec3 &c, const Color &col,
                      const Vec2 &ua, const Vec2 &ub, const Vec2 &uc)
   {
      Vec3 n = cross(b - a, c - a);
      float len = length(n);
      if (len < 1.0e-6f) return;
      n = n / len;
      uint16_t base = static_cast<uint16_t>(mesh_.vertices.size());
      SceneVertex va = makeVertex(a, n, col); va.u = ua.x; va.v = ua.y;
      SceneVertex vb = makeVertex(b, n, col); vb.u = ub.x; vb.v = ub.y;
      SceneVertex vc = makeVertex(c, n, col); vc.u = uc.x; vc.v = uc.y;
      mesh_.vertices.push_back(va);
      mesh_.vertices.push_back(vb);
      mesh_.vertices.push_back(vc);
      mesh_.indices.push_back(base);
      mesh_.indices.push_back(static_cast<uint16_t>(base + 1));
      mesh_.indices.push_back(static_cast<uint16_t>(base + 2));
   }

   void addQuadUV(const Vec3 &a, const Vec3 &b, const Vec3 &c, const Vec3 &d, const Color &col,
                  const Vec2 &ua, const Vec2 &ub, const Vec2 &uc, const Vec2 &ud)
   {
      addTriangleUV(a, b, c, col, ua, ub, uc);
      addTriangleUV(a, c, d, col, ua, uc, ud);
   }

   void addBox(const Vec3 &center, const Vec3 &half, const Color &col)
   {
      const float x0 = center.x - half.x, x1 = center.x + half.x;
      const float y0 = center.y - half.y, y1 = center.y + half.y;
      const float z0 = center.z - half.z, z1 = center.z + half.z;
      const Vec3 p000{x0, y0, z0}, p001{x0, y0, z1};
      const Vec3 p010{x0, y1, z0}, p011{x0, y1, z1};
      const Vec3 p100{x1, y0, z0}, p101{x1, y0, z1};
      const Vec3 p110{x1, y1, z0}, p111{x1, y1, z1};

      addQuad(p010, p011, p111, p110, col); // +Y
      addQuad(p000, p100, p101, p001, col); // -Y
      addQuad(p001, p101, p111, p011, col); // +Z (tyl)
      addQuad(p100, p000, p010, p110, col); // -Z (przod)
      addQuad(p101, p100, p110, p111, col); // +X (prawa)
      addQuad(p000, p001, p011, p010, col); // -X (lewa)
   }

   // Walec wokol osi X (kola, piasty).
   void addCylinderX(const Vec3 &center, float radius, float halfWidth, int segments, const Color &col)
   {
      const float xp = center.x + halfWidth;
      const float xm = center.x - halfWidth;
      std::vector<Vec3> right(static_cast<size_t>(segments) + 1);
      std::vector<Vec3> left(static_cast<size_t>(segments) + 1);
      for (int i = 0; i <= segments; ++i) {
         float a = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segments);
         float y = center.y + radius * std::cos(a);
         float z = center.z + radius * std::sin(a);
         right[static_cast<size_t>(i)] = Vec3{xp, y, z};
         left[static_cast<size_t>(i)] = Vec3{xm, y, z};
      }
      const Vec3 capR{xp, center.y, center.z};
      const Vec3 capL{xm, center.y, center.z};
      for (int i = 0; i < segments; ++i) {
         const Vec3 &r0 = right[static_cast<size_t>(i)];
         const Vec3 &r1 = right[static_cast<size_t>(i + 1)];
         const Vec3 &l0 = left[static_cast<size_t>(i)];
         const Vec3 &l1 = left[static_cast<size_t>(i + 1)];
         addTriangle(capR, r0, r1, col);
         addTriangle(capL, l1, l0, col);
         addQuad(r0, l0, l1, r1, col);
      }
   }

   // Walec wokol osi Y (pnie drzew, slupy).
   void addCylinderY(const Vec3 &center, float radius, float halfHeight, int segments, const Color &col)
   {
      const float yp = center.y + halfHeight;
      const float ym = center.y - halfHeight;
      std::vector<Vec3> top(static_cast<size_t>(segments) + 1);
      std::vector<Vec3> bottom(static_cast<size_t>(segments) + 1);
      for (int i = 0; i <= segments; ++i) {
         float a = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segments);
         float x = center.x + radius * std::cos(a);
         float z = center.z + radius * std::sin(a);
         top[static_cast<size_t>(i)] = Vec3{x, yp, z};
         bottom[static_cast<size_t>(i)] = Vec3{x, ym, z};
      }
      const Vec3 capT{center.x, yp, center.z};
      const Vec3 capB{center.x, ym, center.z};
      for (int i = 0; i < segments; ++i) {
         const Vec3 &t0 = top[static_cast<size_t>(i)];
         const Vec3 &t1 = top[static_cast<size_t>(i + 1)];
         const Vec3 &b0 = bottom[static_cast<size_t>(i)];
         const Vec3 &b1 = bottom[static_cast<size_t>(i + 1)];
         addTriangle(capT, t1, t0, col);
         addTriangle(capB, b0, b1, col);
         addQuad(t0, t1, b1, b0, col);
      }
   }

   // Walec wokol osi Z (klody drewna na pace).
   void addCylinderZ(const Vec3 &center, float radius, float halfLength, int segments, const Color &col)
   {
      const float zp = center.z + halfLength;
      const float zm = center.z - halfLength;
      std::vector<Vec3> front(static_cast<size_t>(segments) + 1);
      std::vector<Vec3> back(static_cast<size_t>(segments) + 1);
      for (int i = 0; i <= segments; ++i) {
         float a = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segments);
         float x = center.x + radius * std::cos(a);
         float y = center.y + radius * std::sin(a);
         front[static_cast<size_t>(i)] = Vec3{x, y, zp};
         back[static_cast<size_t>(i)] = Vec3{x, y, zm};
      }
      const Vec3 capF{center.x, center.y, zp};
      const Vec3 capB{center.x, center.y, zm};
      for (int i = 0; i < segments; ++i) {
         const Vec3 &f0 = front[static_cast<size_t>(i)];
         const Vec3 &f1 = front[static_cast<size_t>(i + 1)];
         const Vec3 &b0 = back[static_cast<size_t>(i)];
         const Vec3 &b1 = back[static_cast<size_t>(i + 1)];
         addTriangle(capF, f0, f1, col);
         addTriangle(capB, b1, b0, col);
         addQuad(f0, b0, b1, f1, col);
      }
   }

   void addConeY(const Vec3 &base, float radius, float height, int segments, const Color &col)
   {
      std::vector<Vec3> ring(static_cast<size_t>(segments) + 1);
      for (int i = 0; i <= segments; ++i) {
         float a = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segments);
         ring[static_cast<size_t>(i)] = Vec3{base.x + radius * std::cos(a), base.y, base.z + radius * std::sin(a)};
      }
      Vec3 tip{base.x, base.y + height, base.z};
      Vec3 bottom{base.x, base.y, base.z};
      for (int i = 0; i < segments; ++i) {
         const Vec3 &r0 = ring[static_cast<size_t>(i)];
         const Vec3 &r1 = ring[static_cast<size_t>(i + 1)];
         addTriangle(r0, tip, r1, col);
         addTriangle(bottom, r0, r1, col);
      }
   }

   // Maly plaski dysk (tafla wody).
   void addDiscY(const Vec3 &center, float rx, float rz, int segments, const Color &col)
   {
      std::vector<Vec3> ring(static_cast<size_t>(segments) + 1);
      for (int i = 0; i <= segments; ++i) {
         float a = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segments);
         ring[static_cast<size_t>(i)] = Vec3{center.x + rx * std::cos(a), center.y, center.z + rz * std::sin(a)};
      }
      Vec3 top{center.x, center.y, center.z};
      for (int i = 0; i < segments; ++i) {
         addTriangle(top, ring[static_cast<size_t>(i + 1)], ring[static_cast<size_t>(i)], col);
      }
   }

   Mesh3D take() { return std::move(mesh_); }

private:
   static SceneVertex makeVertex(const Vec3 &p, const Vec3 &n, const Color &c)
   {
      SceneVertex v{};
      v.px = p.x; v.py = p.y; v.pz = p.z;
      v.nx = n.x; v.ny = n.y; v.nz = n.z;
      v.r = c.r; v.g = c.g; v.b = c.b;
      return v;
   }

   Mesh3D mesh_{};
};

} // namespace swampu
