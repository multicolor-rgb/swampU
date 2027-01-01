#include "vehicle.hpp"

#include <cmath>

#include <vpad/input.h>

#include "mesh_builder.hpp"

namespace swampu
{
namespace
{

void shiftOriginToCg(Mesh3D &mesh)
{
   for (SceneVertex &v : mesh.vertices) v.py -= 1.0f;
}

} // namespace

void Vehicle::reset(const Level &level, const MudMap *mudMap)
{
   physics_.reset(level, mudMap);
}

void Vehicle::update(float dt, const InputState &input, const Level &level, MudMap *mudMap)
{
   if (input.pressed(VPAD_BUTTON_X)) {
      toggleFourWD();
   }
   if (input.pressed(VPAD_BUTTON_Y)) {
      toggleDiffLock();
   }
   if (input.pressed(VPAD_BUTTON_R)) {
      toggleLowRange();
   }
   physics_.step(dt, input.leftY, input.leftX, level, mudMap);
}

Mesh3D Vehicle::buildBodyMesh()
{
   MeshBuilder mb;

   const Color body{0.205f, 0.345f, 0.215f};
   const Color bodyDark{0.125f, 0.215f, 0.150f};
   const Color steel{0.075f, 0.090f, 0.090f};
   const Color glass{0.045f, 0.095f, 0.115f};
   const Color headlight{1.000f, 0.880f, 0.590f};
   const Color taillight{0.640f, 0.085f, 0.050f};
   const Color bedFloor{0.120f, 0.100f, 0.075f};
   const Color rust{0.420f, 0.290f, 0.180f};

   // Podwozie i dolna rama.
   mb.addBox(Vec3{0.0f, 0.86f, 0.00f}, Vec3{0.93f, 0.28f, 2.04f}, bodyDark);
   mb.addBox(Vec3{0.0f, 1.10f, -0.05f}, Vec3{1.00f, 0.32f, 2.08f}, body);

   // Maska (przod = -Z).
   mb.addBox(Vec3{0.0f, 1.48f, -1.38f}, Vec3{0.92f, 0.10f, 0.74f}, body);
   mb.addBox(Vec3{0.0f, 1.57f, -1.95f}, Vec3{0.86f, 0.035f, 0.10f}, bodyDark);

   // Kabina.
   mb.addBox(Vec3{0.0f, 1.78f, 0.26f}, Vec3{0.83f, 0.39f, 0.80f}, glass);
   mb.addBox(Vec3{0.0f, 2.225f, 0.26f}, Vec3{0.90f, 0.075f, 0.90f}, body);
   mb.addBox(Vec3{0.0f, 2.315f, 0.26f}, Vec3{0.70f, 0.025f, 0.72f}, bodyDark);

   for (float sx : {-1.0f, 1.0f}) {
      mb.addBox(Vec3{sx * 0.83f, 1.80f, -0.50f}, Vec3{0.055f, 0.38f, 0.055f}, body);
      mb.addBox(Vec3{sx * 0.85f, 1.80f, 0.26f}, Vec3{0.045f, 0.38f, 0.045f}, bodyDark);
      mb.addBox(Vec3{sx * 0.83f, 1.80f, 1.02f}, Vec3{0.055f, 0.38f, 0.055f}, body);
      mb.addBox(Vec3{sx * 0.72f, 2.37f, 0.26f}, Vec3{0.035f, 0.035f, 0.82f}, steel);
      mb.addBox(Vec3{sx * 1.10f, 1.70f, -0.40f}, Vec3{0.11f, 0.075f, 0.10f}, steel);
      mb.addBox(Vec3{sx * 1.01f, 0.60f, -0.05f}, Vec3{0.075f, 0.050f, 0.72f}, steel);
   }
   for (float z : {-0.40f, 0.26f, 0.92f}) {
      mb.addBox(Vec3{0.0f, 2.37f, z}, Vec3{0.76f, 0.030f, 0.035f}, steel);
   }

   // Paka.
   mb.addBox(Vec3{0.0f, 1.385f, 1.58f}, Vec3{0.89f, 0.045f, 0.50f}, bedFloor);
   for (float sx : {-1.0f, 1.0f}) {
      mb.addBox(Vec3{sx * 0.93f, 1.56f, 1.58f}, Vec3{0.060f, 0.20f, 0.51f}, body);
      mb.addBox(Vec3{sx * 0.925f, 1.775f, 1.58f}, Vec3{0.075f, 0.030f, 0.53f}, bodyDark);
   }
   mb.addBox(Vec3{0.0f, 1.56f, 2.065f}, Vec3{0.90f, 0.20f, 0.050f}, body);
   mb.addBox(Vec3{0.0f, 1.775f, 2.065f}, Vec3{0.93f, 0.030f, 0.060f}, bodyDark);
   mb.addBox(Vec3{0.0f, 1.56f, 1.10f}, Vec3{0.88f, 0.20f, 0.045f}, bodyDark);

   // Zderzaki, atrapa, swiatla, blotniki.
   mb.addBox(Vec3{0.0f, 0.82f, -2.13f}, Vec3{1.02f, 0.15f, 0.10f}, steel);
   mb.addBox(Vec3{0.0f, 0.82f, 2.13f}, Vec3{1.02f, 0.15f, 0.10f}, steel);
   mb.addBox(Vec3{0.0f, 1.34f, -2.09f}, Vec3{0.36f, 0.13f, 0.045f}, steel);
   for (float sx : {-1.0f, 1.0f}) {
      mb.addBox(Vec3{sx * 0.67f, 1.35f, -2.08f}, Vec3{0.17f, 0.11f, 0.045f}, headlight);
      mb.addBox(Vec3{sx * 0.86f, 1.30f, 2.095f}, Vec3{0.09f, 0.13f, 0.045f}, taillight);
      mb.addBox(Vec3{sx * 0.98f, 1.10f, -1.32f}, Vec3{0.16f, 0.055f, 0.62f}, bodyDark);
      mb.addBox(Vec3{sx * 0.98f, 1.10f, 1.42f}, Vec3{0.16f, 0.055f, 0.62f}, bodyDark);
   }
   mb.addBox(Vec3{0.0f, 1.24f, 2.12f}, Vec3{0.22f, 0.075f, 0.025f}, rust);

   Mesh3D mesh = mb.take();
   shiftOriginToCg(mesh);
   return mesh;
}

Mesh3D Vehicle::buildCargoMesh()
{
   MeshBuilder mb;
   const Color logBark{0.290f, 0.185f, 0.100f};
   const Color logEnd{0.455f, 0.335f, 0.190f};
   const Color crate{0.455f, 0.325f, 0.175f};
   const Color crateBand{0.255f, 0.175f, 0.095f};
   const Color toolbox{0.410f, 0.115f, 0.070f};
   const Color steel{0.115f, 0.130f, 0.135f};

   // 4 klody drewna (3 dol + 1 gora) wzdluz osi Z.
   const float lx[4] = {-0.40f, 0.0f, 0.40f, 0.0f};
   const float ly[4] = {1.57f, 1.57f, 1.57f, 1.79f};
   const float lz[4] = {1.70f, 1.70f, 1.70f, 1.73f};
   for (int i = 0; i < 4; ++i) {
      mb.addCylinderZ(Vec3{lx[i], ly[i], lz[i]}, 0.13f, 0.38f, 8, logBark);
      mb.addCylinderZ(Vec3{lx[i], ly[i], lz[i] - 0.382f}, 0.115f, 0.008f, 8, logEnd);
      mb.addCylinderZ(Vec3{lx[i], ly[i], lz[i] + 0.382f}, 0.115f, 0.008f, 8, logEnd);
   }

   // 2 skrzynki drewniane po bokach.
   for (float sx : {-1.0f, 1.0f}) {
      mb.addBox(Vec3{sx * 0.66f, 1.70f, 1.62f}, Vec3{0.16f, 0.24f, 0.28f}, crate);
      mb.addBox(Vec3{sx * 0.66f, 1.70f, 1.62f}, Vec3{0.168f, 0.055f, 0.288f}, crateBand);
   }

   // 1 skrzynka narzedziowa przy kabinie.
   mb.addBox(Vec3{0.0f, 1.565f, 1.22f}, Vec3{0.32f, 0.13f, 0.115f}, toolbox);
   mb.addBox(Vec3{0.0f, 1.705f, 1.22f}, Vec3{0.34f, 0.025f, 0.13f}, steel);
   mb.addBox(Vec3{0.0f, 1.60f, 1.107f}, Vec3{0.10f, 0.045f, 0.016f}, steel);

   Mesh3D mesh = mb.take();
   shiftOriginToCg(mesh);
   return mesh;
}

Mesh3D Vehicle::buildWheelMesh()
{
   MeshBuilder mb;
   const Color tire{0.040f, 0.045f, 0.046f};
   const Color rim{0.430f, 0.350f, 0.250f};
   const Color steel{0.085f, 0.095f, 0.095f};
   mb.addCylinderX(Vec3{0.0f, 0.0f, 0.0f}, 0.52f, 0.21f, 16, tire);
   mb.addCylinderX(Vec3{0.0f, 0.0f, 0.0f}, 0.29f, 0.222f, 12, rim);
   mb.addCylinderX(Vec3{0.0f, 0.0f, 0.0f}, 0.105f, 0.232f, 8, steel);
   // Bieznik: 10 lekkich klepek dodajacych czytelny obrot kola.
   for (int i = 0; i < 10; ++i) {
      float a = (2.0f * kPi * static_cast<float>(i)) / 10.0f;
      Vec3 p{0.0f, std::cos(a) * 0.50f, std::sin(a) * 0.50f};
      Vec3 tangent{-0.0f, -std::sin(a), std::cos(a)};
      Vec3 radial{0.0f, std::cos(a), std::sin(a)};
      (void)tangent;
      mb.addBox(p + radial * 0.02f, Vec3{0.222f, 0.035f, 0.065f}, tire);
   }
   return mb.take();
}

Mesh3D Vehicle::buildBeamMesh()
{
   MeshBuilder mb;
   const Color beamCol{1.00f, 0.86f, 0.58f};
   const int segs = 8;
   for (float hx : {-0.67f, 0.67f}) {
      Vec3 nearC{hx, 0.35f, -2.18f};
      Vec3 farC{hx * 1.25f, -0.68f, -11.5f};
      float rNear = 0.12f;
      float rFar = 2.65f;
      for (int i = 0; i < segs; ++i) {
         float a0 = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segs);
         float a1 = (2.0f * kPi * static_cast<float>(i + 1)) / static_cast<float>(segs);
         Vec3 n0{nearC.x + std::cos(a0) * rNear, nearC.y + std::sin(a0) * rNear, nearC.z};
         Vec3 n1{nearC.x + std::cos(a1) * rNear, nearC.y + std::sin(a1) * rNear, nearC.z};
         Vec3 f0{farC.x + std::cos(a0) * rFar, farC.y + std::sin(a0) * rFar, farC.z};
         Vec3 f1{farC.x + std::cos(a1) * rFar, farC.y + std::sin(a1) * rFar, farC.z};
         float v0 = static_cast<float>(i) / static_cast<float>(segs);
         float v1 = static_cast<float>(i + 1) / static_cast<float>(segs);
         mb.addQuadUV(n0, n1, f1, f0, beamCol,
                      Vec2{0.0f, v0}, Vec2{0.0f, v1}, Vec2{1.0f, v1}, Vec2{1.0f, v0});
      }
   }
   return mb.take();
}

} // namespace swampu
