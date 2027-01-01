#pragma once
// ============================================================================
//  SwampU — minimalna matematyka 3D (bez glm i bez wyjatkow).
//  Macierze sa kolumnowe (column-major), zgodne z ukladem std140 / GX2.
// ============================================================================
#include <cmath>
#include <cstdint>

namespace swampu
{
inline constexpr float kPi = 3.14159265358979323846f;

inline float radians(float deg) { return deg * (kPi / 180.0f); }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float smoothstepf(float e0, float e1, float x)
{
   float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
   return t * t * (3.0f - 2.0f * t);
}

struct Vec2
{
   float x = 0.0f;
   float y = 0.0f;
};

struct Vec3
{
   float x = 0.0f;
   float y = 0.0f;
   float z = 0.0f;

   Vec3() = default;
   Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
   explicit Vec3(float s) : x(s), y(s), z(s) {}
};

inline Vec3 operator+(const Vec3 &a, const Vec3 &b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator-(const Vec3 &a) { return {-a.x, -a.y, -a.z}; }
inline Vec3 operator*(const Vec3 &a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline Vec3 operator*(float s, const Vec3 &a) { return a * s; }
inline Vec3 operator/(const Vec3 &a, float s) { return {a.x / s, a.y / s, a.z / s}; }
inline Vec3 &operator+=(Vec3 &a, const Vec3 &b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
inline Vec3 &operator-=(Vec3 &a, const Vec3 &b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; return a; }
inline Vec3 &operator*=(Vec3 &a, float s) { a.x *= s; a.y *= s; a.z *= s; return a; }

inline float dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3 &a, const Vec3 &b)
{
   return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float lengthSq(const Vec3 &v) { return dot(v, v); }
inline float length(const Vec3 &v) { return std::sqrt(lengthSq(v)); }
inline Vec3 normalize(const Vec3 &v)
{
   float len = length(v);
   return len > 1.0e-6f ? v / len : Vec3{0.0f, 0.0f, 0.0f};
}
inline Vec3 lerp(const Vec3 &a, const Vec3 &b, float t) { return a + (b - a) * t; }

struct Vec4
{
   float x = 0.0f;
   float y = 0.0f;
   float z = 0.0f;
   float w = 0.0f;
};

// Kolumnowo: m[col * 4 + row].
struct Mat4
{
   float m[16] = {1.0f, 0.0f, 0.0f, 0.0f,
                  0.0f, 1.0f, 0.0f, 0.0f,
                  0.0f, 0.0f, 1.0f, 0.0f,
                  0.0f, 0.0f, 0.0f, 1.0f};

   float &at(int col, int row) { return m[col * 4 + row]; }
   float at(int col, int row) const { return m[col * 4 + row]; }

   static Mat4 identity() { return Mat4{}; }

   static Mat4 translation(const Vec3 &t)
   {
      Mat4 r;
      r.at(3, 0) = t.x;
      r.at(3, 1) = t.y;
      r.at(3, 2) = t.z;
      return r;
   }

   static Mat4 scaling(const Vec3 &s)
   {
      Mat4 r;
      r.at(0, 0) = s.x;
      r.at(1, 1) = s.y;
      r.at(2, 2) = s.z;
      return r;
   }

   static Mat4 rotationX(float a)
   {
      Mat4 r;
      float c = std::cos(a), s = std::sin(a);
      r.at(1, 1) = c;  r.at(2, 1) = -s;
      r.at(1, 2) = s;  r.at(2, 2) = c;
      return r;
   }

   static Mat4 rotationY(float a)
   {
      Mat4 r;
      float c = std::cos(a), s = std::sin(a);
      r.at(0, 0) = c;  r.at(2, 0) = s;
      r.at(0, 2) = -s; r.at(2, 2) = c;
      return r;
   }

   static Mat4 rotationZ(float a)
   {
      Mat4 r;
      float c = std::cos(a), s = std::sin(a);
      r.at(0, 0) = c;  r.at(1, 0) = -s;
      r.at(0, 1) = s;  r.at(1, 1) = c;
      return r;
   }

   // Macierz z bazy ortonormalnej: kolumny = osie X, Y, Z i pozycja.
   static Mat4 fromBasis(const Vec3 &xAxis, const Vec3 &yAxis, const Vec3 &zAxis, const Vec3 &origin)
   {
      Mat4 r;
      r.at(0, 0) = xAxis.x; r.at(0, 1) = xAxis.y; r.at(0, 2) = xAxis.z;
      r.at(1, 0) = yAxis.x; r.at(1, 1) = yAxis.y; r.at(1, 2) = yAxis.z;
      r.at(2, 0) = zAxis.x; r.at(2, 1) = zAxis.y; r.at(2, 2) = zAxis.z;
      r.at(3, 0) = origin.x; r.at(3, 1) = origin.y; r.at(3, 2) = origin.z;
      return r;
   }
};

inline Mat4 operator*(const Mat4 &a, const Mat4 &b)
{
   Mat4 r;
   for (int col = 0; col < 4; ++col) {
      for (int row = 0; row < 4; ++row) {
         float sum = 0.0f;
         for (int k = 0; k < 4; ++k) {
            sum += a.at(k, row) * b.at(col, k);
         }
         r.at(col, row) = sum;
      }
   }
   return r;
}

inline Vec4 operator*(const Mat4 &a, const Vec4 &v)
{
   Vec4 r;
   r.x = a.at(0, 0) * v.x + a.at(1, 0) * v.y + a.at(2, 0) * v.z + a.at(3, 0) * v.w;
   r.y = a.at(0, 1) * v.x + a.at(1, 1) * v.y + a.at(2, 1) * v.z + a.at(3, 1) * v.w;
   r.z = a.at(0, 2) * v.x + a.at(1, 2) * v.y + a.at(2, 2) * v.z + a.at(3, 2) * v.w;
   r.w = a.at(0, 3) * v.x + a.at(1, 3) * v.y + a.at(2, 3) * v.z + a.at(3, 3) * v.w;
   return r;
}

inline Vec3 transformPoint(const Mat4 &m, const Vec3 &p)
{
   Vec4 r = m * Vec4{p.x, p.y, p.z, 1.0f};
   return {r.x, r.y, r.z};
}

// Perspectywa GL (clip space z w [-1, 1]), zgodna z GX2.
inline Mat4 perspective(float fovYRadians, float aspect, float zNear, float zFar)
{
   Mat4 r;
   for (float &v : r.m) v = 0.0f;
   float f = 1.0f / std::tan(fovYRadians * 0.5f);
   r.at(0, 0) = f / aspect;
   r.at(1, 1) = f;
   r.at(2, 2) = (zFar + zNear) / (zNear - zFar);
   r.at(3, 2) = (2.0f * zFar * zNear) / (zNear - zFar);
   r.at(2, 3) = -1.0f;
   return r;
}

inline Mat4 lookAt(const Vec3 &eye, const Vec3 &target, const Vec3 &worldUp)
{
   Vec3 f = normalize(target - eye);       // kierunek patrzenia
   Vec3 r = normalize(cross(f, worldUp));  // prawo
   Vec3 u = cross(r, f);                   // gora kamery
   Mat4 m;
   m.at(0, 0) = r.x;  m.at(1, 0) = r.y;  m.at(2, 0) = r.z;  m.at(3, 0) = -dot(r, eye);
   m.at(0, 1) = u.x;  m.at(1, 1) = u.y;  m.at(2, 1) = u.z;  m.at(3, 1) = -dot(u, eye);
   m.at(0, 2) = -f.x; m.at(1, 2) = -f.y; m.at(2, 2) = -f.z; m.at(3, 2) = dot(f, eye);
   m.at(0, 3) = 0.0f; m.at(1, 3) = 0.0f; m.at(2, 3) = 0.0f; m.at(3, 3) = 1.0f;
   return m;
}

} // namespace swampu
