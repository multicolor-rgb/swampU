#include "level.hpp"

#include <algorithm>
#include <cmath>

#include "mesh_builder.hpp"

namespace swampu
{
namespace
{
float zoneK(float x, float z, const SwampZone &zone)
{
   float dx = (x - Terrain::trailCenterX(zone.z)) / zone.rx;
   float dz = (z - zone.z) / zone.rz;
   float r = std::sqrt(dx * dx + dz * dz);
   return 1.0f - smoothstepf(0.45f, 1.05f, r);
}

uint32_t mix32(uint32_t &state)
{
   state = state * 1664525u + 1013904223u;
   return state;
}

float rnd01(uint32_t &state)
{
   return static_cast<float>((mix32(state) >> 8) & 0xFFFFFFu) / 16777215.0f;
}

void addReedClump(MeshBuilder &mb, float x, float z, float h, uint32_t &seed)
{
   const Color reedA{0.36f, 0.39f, 0.17f};
   const Color reedB{0.49f, 0.44f, 0.21f};
   for (int i = 0; i < 3; ++i) {
      float ox = (rnd01(seed) - 0.5f) * 0.55f;
      float oz = (rnd01(seed) - 0.5f) * 0.55f;
      float w = 0.055f + rnd01(seed) * 0.035f;
      float hh = 0.65f + rnd01(seed) * 0.65f;
      float leanX = (rnd01(seed) - 0.5f) * 0.35f;
      float leanZ = (rnd01(seed) - 0.5f) * 0.35f;
      Vec3 base{x + ox, h - 0.02f, z + oz};
      Vec3 tip{x + ox + leanX, h + hh, z + oz + leanZ};
      Color c = (i & 1) ? reedA : reedB;
      mb.addTriangle(base + Vec3{-w, 0.0f, 0.0f}, base + Vec3{w, 0.0f, 0.0f}, tip, c);
      mb.addTriangle(base + Vec3{0.0f, 0.0f, -w}, base + Vec3{0.0f, 0.0f, w}, tip, c);
   }
}

void addSign(MeshBuilder &mb, const Terrain &terrain, float x, float z, float h)
{
   const Color wood{0.32f, 0.22f, 0.125f};
   const Color woodDark{0.19f, 0.13f, 0.075f};
   const Color paint{0.52f, 0.40f, 0.22f};
   mb.addBox(Vec3{x, h + 1.05f, z}, Vec3{0.09f, 1.05f, 0.09f}, woodDark);
   mb.addBox(Vec3{x, h + 1.75f, z - 0.03f}, Vec3{0.85f, 0.27f, 0.065f}, wood);
   mb.addBox(Vec3{x, h + 1.75f, z - 0.10f}, Vec3{0.68f, 0.10f, 0.015f}, paint);
   (void)terrain;
}

} // namespace

Level::Level(const Terrain &terrain) : terrain_(terrain)
{
   bridgeCenterX_ = Terrain::trailCenterX(0.5f * (bridgeZ0_ + bridgeZ1_));
   float h0 = terrain_.heightAt(bridgeCenterX_, bridgeZ0_);
   float h1 = terrain_.heightAt(bridgeCenterX_, bridgeZ1_);
   bridgeY_ = std::max(h0, h1) + 0.16f;
   riverLevel_ = terrain_.heightAt(Terrain::trailCenterX(Terrain::kRiverZ), Terrain::kRiverZ) + 1.15f;

   // Drzewa bagienne po obu stronach traktu (punkty zaczepu wyciagarki).
   uint32_t seed = 0x5A17C0DEu;
   for (float z = 12.0f; z > -272.0f; z -= 10.5f) {
      for (int side = -1; side <= 1; side += 2) {
         float zz = z + (rnd01(seed) - 0.5f) * 5.0f;
         float lateral = 5.2f + rnd01(seed) * 5.0f;
         float x = Terrain::trailCenterX(zz) + static_cast<float>(side) * lateral;
         if (std::fabs(zz - Terrain::kRiverZ) < 14.0f) continue;
         if (std::fabs(zz - Terrain::kBaseZ) < 15.0f) continue;
         if (!Terrain::inWorld(x, zz)) continue;
         SurfaceInfo si = surfaceAt(x, zz);
         if (si.water > 0.35f) continue;
         TreeAnchor tree{};
         tree.base = Vec3{x, terrain_.heightAt(x, zz), zz};
         tree.radius = 0.28f + rnd01(seed) * 0.20f;
         tree.anchor = tree.base + Vec3{0.0f, 1.55f, 0.0f};
         trees_.push_back(tree);
      }
   }
}

Vec3 Level::startPoint() const
{
   return Vec3{Terrain::kSpawnX, terrain_.heightAt(Terrain::kSpawnX, Terrain::kSpawnZ), Terrain::kSpawnZ};
}

Vec3 Level::basePoint() const
{
   float x = Terrain::baseX();
   float z = Terrain::kBaseZ + 7.0f;
   return Vec3{x, terrain_.heightAt(x, z), z};
}

bool Level::onBridge(float x, float z, float *height) const
{
   if (z < bridgeZ0_ || z > bridgeZ1_) return false;
   if (std::fabs(x - bridgeCenterX_) > bridgeHalfWidth_) return false;
   if (height) *height = bridgeY_;
   return true;
}

SurfaceInfo Level::surfaceAt(float x, float z) const
{
   SurfaceInfo out{};
   float bridgeH = 0.0f;
   if (onBridge(x, z, &bridgeH)) {
      out.height = bridgeH;
      out.normal = Vec3{0.0f, 1.0f, 0.0f};
      out.mud = 0.0f;
      out.water = 0.0f;
      out.bridge = true;
      return out;
   }

   out.height = terrain_.heightAt(x, z);
   out.normal = terrain_.normalAt(x, z);

   // Blotny trakt.
   float trail = std::fabs(x - Terrain::trailCenterX(z));
   out.mud = 0.20f * smoothstepf(5.2f, 1.2f, trail);

   // Strefy.
   int zoneCount = 0;
   const SwampZone *zones = terrainZones(zoneCount);
   for (int i = 0; i < zoneCount; ++i) {
      float k = zoneK(x, z, zones[i]);
      if (k <= 0.0f) continue;
      out.mud = std::max(out.mud, zones[i].mud * k);
      out.water = std::max(out.water, zones[i].water * k);
   }

   // Rzeka (poza mostem).
   float rdz = std::fabs(z - Terrain::kRiverZ);
   float rdx = std::fabs(x - Terrain::trailCenterX(Terrain::kRiverZ));
   float river = (1.0f - smoothstepf(6.0f, 12.0f, rdz))
               * (1.0f - smoothstepf(20.0f, 30.0f, rdx));
   if (river > 0.01f) {
      out.mud = std::max(out.mud, 0.55f * river);
      if (out.height < riverLevel_ + 0.10f) out.water = std::max(out.water, river);
   }

   // Baza i start sa suche.
   float baseDist = std::sqrt((x - Terrain::baseX()) * (x - Terrain::baseX())
                            + (z - Terrain::kBaseZ) * (z - Terrain::kBaseZ));
   float dry = 1.0f - smoothstepf(10.0f, 20.0f, baseDist);
   dry = std::max(dry, 1.0f - smoothstepf(8.0f, 18.0f,
          std::sqrt((x - Terrain::kSpawnX) * (x - Terrain::kSpawnX)
                  + (z - Terrain::kSpawnZ) * (z - Terrain::kSpawnZ))));
   out.mud *= (1.0f - dry * 0.92f);
   out.water *= (1.0f - dry);

   return out;
}

void Level::buildProps(Mesh3D &mesh) const
{
   MeshBuilder mb;
   const Color bark{0.145f, 0.115f, 0.082f};
   const Color barkMoss{0.115f, 0.145f, 0.090f};
   const Color leafDark{0.075f, 0.135f, 0.080f};
   const Color leafMid{0.115f, 0.185f, 0.095f};
   const Color leafSun{0.165f, 0.215f, 0.105f};

   for (size_t i = 0; i < trees_.size(); ++i) {
      const TreeAnchor &tree = trees_[i];
      float th = 3.6f + static_cast<float>(i % 4) * 0.25f;
      mb.addCylinderY(tree.base + Vec3{0.0f, th * 0.5f, 0.0f}, tree.radius, th * 0.5f, 6, bark);
      mb.addCylinderY(tree.base + Vec3{0.0f, 0.9f, 0.0f}, tree.radius * 1.20f, 0.35f, 6, barkMoss);
      Vec3 canopyBase = tree.base + Vec3{0.0f, th - 0.55f, 0.0f};
      mb.addConeY(canopyBase, 1.85f, 2.6f, 7, leafDark);
      mb.addConeY(canopyBase + Vec3{0.15f, 1.0f, -0.10f}, 1.45f, 2.45f, 7, leafMid);
      mb.addConeY(canopyBase + Vec3{-0.10f, 2.0f, 0.12f}, 0.95f, 2.15f, 6, leafSun);
   }

   // Trzciny wokol niecek i brzegow rzeki.
   uint32_t reedSeed = 0x0BADF00Du;
   int zoneCount = 0;
   const SwampZone *zones = terrainZones(zoneCount);
   for (int i = 0; i < zoneCount; ++i) {
      if (zones[i].water < 0.35f) continue;
      float cx = Terrain::trailCenterX(zones[i].z);
      for (int r = 0; r < 24; ++r) {
         float a = (2.0f * kPi * static_cast<float>(r)) / 24.0f + rnd01(reedSeed) * 0.18f;
         float rr = 0.88f + rnd01(reedSeed) * 0.26f;
         float x = cx + std::cos(a) * zones[i].rx * rr;
         float z = zones[i].z + std::sin(a) * zones[i].rz * rr;
         addReedClump(mb, x, z, terrain_.heightAt(x, z), reedSeed);
      }
   }
   float riverCx = Terrain::trailCenterX(Terrain::kRiverZ);
   for (int side = -1; side <= 1; side += 2) {
      for (int i = 0; i < 34; ++i) {
         float x = riverCx - 25.0f + static_cast<float>(i) * (50.0f / 33.0f) + (rnd01(reedSeed) - 0.5f) * 0.8f;
         float z = Terrain::kRiverZ + static_cast<float>(side) * (8.5f + rnd01(reedSeed) * 3.0f);
         addReedClump(mb, x, z, terrain_.heightAt(x, z), reedSeed);
      }
   }

   // Baza Polnocna: szopa, skrzynie, beczka, brama i maszt.
   const float bx = Terrain::baseX();
   const float bz = Terrain::kBaseZ;
   const float by = Terrain::kBaseY;
   const Color wall{0.265f, 0.215f, 0.155f};
   const Color wallDark{0.185f, 0.145f, 0.105f};
   const Color roof{0.170f, 0.140f, 0.125f};
   const Color timber{0.300f, 0.205f, 0.120f};
   const Color crate{0.400f, 0.285f, 0.155f};
   const Color barrel{0.190f, 0.230f, 0.190f};
   mb.addBox(Vec3{bx - 8.0f, by + 1.65f, bz - 1.5f}, Vec3{3.0f, 1.65f, 2.5f}, wall);
   mb.addBox(Vec3{bx - 8.0f, by + 0.45f, bz - 1.5f}, Vec3{3.08f, 0.45f, 2.58f}, wallDark);
   mb.addBox(Vec3{bx - 8.0f, by + 3.45f, bz - 1.5f}, Vec3{3.35f, 0.22f, 2.85f}, roof);
   mb.addBox(Vec3{bx - 8.0f, by + 1.25f, bz + 1.04f}, Vec3{1.15f, 1.25f, 0.06f}, timber);
   mb.addBox(Vec3{bx - 8.0f, by + 2.75f, bz + 1.06f}, Vec3{1.40f, 0.16f, 0.05f}, wallDark);
   for (float sx : {-1.0f, 1.0f}) {
      mb.addBox(Vec3{bx + sx * 5.2f, by + 1.45f, bz + 8.5f}, Vec3{0.18f, 1.45f, 0.18f}, timber);
   }
   mb.addBox(Vec3{bx, by + 2.65f, bz + 8.5f}, Vec3{5.6f, 0.18f, 0.18f}, wallDark);
   mb.addBox(Vec3{bx, by + 2.65f, bz + 8.5f}, Vec3{2.3f, 0.32f, 0.08f}, crate);
   mb.addBox(Vec3{bx + 1.8f, by + 0.45f, bz + 2.0f}, Vec3{0.65f, 0.45f, 0.65f}, crate);
   mb.addBox(Vec3{bx + 3.1f, by + 0.38f, bz + 2.4f}, Vec3{0.55f, 0.38f, 0.55f}, crate);
   mb.addCylinderY(Vec3{bx + 4.3f, by + 0.55f, bz + 1.2f}, 0.34f, 0.55f, 8, barrel);
   mb.addBox(Vec3{bx + 6.0f, by + 4.8f, bz - 2.0f}, Vec3{0.10f, 4.8f, 0.10f}, timber);
   mb.addBox(Vec3{bx + 6.0f, by + 9.2f, bz - 2.0f}, Vec3{0.85f, 0.45f, 0.04f}, Color{0.55f, 0.30f, 0.12f});

   addSign(mb, terrain_, Terrain::kSpawnX + 4.2f, Terrain::kSpawnZ - 7.0f,
           terrain_.heightAt(Terrain::kSpawnX + 4.2f, Terrain::kSpawnZ - 7.0f));

   mesh = mb.take();
}

void Level::buildBridge(Mesh3D &mesh) const
{
   MeshBuilder mb;
   const Color plankA{0.335f, 0.235f, 0.135f};
   const Color plankB{0.285f, 0.195f, 0.115f};
   const Color beam{0.185f, 0.130f, 0.080f};
   const Color rail{0.270f, 0.190f, 0.110f};
   const float width = bridgeHalfWidth_ * 2.0f;
   const float length = bridgeZ1_ - bridgeZ0_;
   const float zc = 0.5f * (bridgeZ0_ + bridgeZ1_);

   // Deski poprzeczne.
   int planks = static_cast<int>(length / 0.58f);
   for (int i = 0; i < planks; ++i) {
      float z = bridgeZ0_ + (static_cast<float>(i) + 0.5f) * (length / static_cast<float>(planks));
      mb.addBox(Vec3{bridgeCenterX_, bridgeY_ - 0.075f, z},
                Vec3{bridgeHalfWidth_, 0.075f, (length / static_cast<float>(planks)) * 0.44f},
                (i & 1) ? plankA : plankB);
   }

   // Podluznice.
   for (float sx : {-1.0f, 1.0f}) {
      mb.addBox(Vec3{bridgeCenterX_ + sx * 1.85f, bridgeY_ - 0.24f, zc},
                Vec3{0.15f, 0.15f, length * 0.5f}, beam);
   }

   // Slupy i barierki.
   for (float sx : {-1.0f, 1.0f}) {
      float px = bridgeCenterX_ + sx * (bridgeHalfWidth_ - 0.12f);
      for (int i = 0; i <= 4; ++i) {
         float z = bridgeZ0_ + (length * static_cast<float>(i)) / 4.0f;
         float bottom = terrain_.heightAt(px, z) - 0.35f;
         float top = bridgeY_ + 0.95f;
         float mid = 0.5f * (bottom + top);
         mb.addBox(Vec3{px, mid, z}, Vec3{0.10f, (top - bottom) * 0.5f, 0.10f}, beam);
      }
      mb.addBox(Vec3{px, bridgeY_ + 0.82f, zc}, Vec3{0.08f, 0.07f, length * 0.5f}, rail);
   }

   (void)width;
   mesh = mb.take();
}

void Level::buildWater(Mesh3D &mesh) const
{
   MeshBuilder mb;
   const Color riverCol{0.085f, 0.145f, 0.145f};
   const Color pondCol{0.095f, 0.150f, 0.125f};
   const float cx = Terrain::trailCenterX(Terrain::kRiverZ);
   const float y = riverLevel_;
   const float x0 = cx - 27.0f, x1 = cx + 27.0f;
   const float z0 = Terrain::kRiverZ - 10.5f, z1 = Terrain::kRiverZ + 10.5f;
   // Tafla rzeki (plaszczyzna dzielona na paski, by bylo ciasniej przy brzegach).
   const int nx = 6;
   for (int ix = 0; ix < nx; ++ix) {
      float ax = lerpf(x0, x1, static_cast<float>(ix) / nx);
      float bx2 = lerpf(x0, x1, static_cast<float>(ix + 1) / nx);
      Vec3 a{ax, y, z0}, b{bx2, y, z0}, c{bx2, y, z1}, d{ax, y, z1};
      mb.addQuad(a, d, c, b, riverCol);
   }

   int zoneCount = 0;
   const SwampZone *zones = terrainZones(zoneCount);
   for (int i = 0; i < zoneCount; ++i) {
      if (zones[i].water < 0.30f) continue;
      float zx = Terrain::trailCenterX(zones[i].z);
      Vec3 c{zx, Terrain::zoneWaterY(zones[i]), zones[i].z};
      mb.addDiscY(c, zones[i].rx * 0.82f, zones[i].rz * 0.82f, 24, pondCol);
   }
   mesh = mb.take();
}

} // namespace swampu
