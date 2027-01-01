#include "terrain.hpp"

#include <algorithm>
#include <cmath>

namespace swampu
{
namespace
{
const SwampZone kZones[] = {
   {-28.0f, 4.5f, 6.0f, 0.55f, 0.62f, 0.60f},
   {-66.0f, 5.5f, 11.0f, 0.50f, 0.96f, 0.20f},
   {-150.0f, 5.0f, 7.0f, 0.60f, 0.76f, 0.65f},
   {-198.0f, 6.0f, 13.0f, 0.55f, 0.96f, 0.25f},
   {-238.0f, 4.5f, 6.0f, 0.55f, 0.76f, 0.60f},
   {-262.0f, 4.0f, 4.0f, 0.35f, 0.62f, 0.38f},
};

float zoneInfluence(float x, float z, const SwampZone &zone, float *outNormalized = nullptr)
{
   float dx = (x - Terrain::trailCenterX(zone.z)) / zone.rx;
   float dz = (z - zone.z) / zone.rz;
   float r = std::sqrt(dx * dx + dz * dz);
   if (outNormalized) *outNormalized = r;
   return 1.0f - smoothstepf(0.55f, 1.0f, r);
}
} // namespace

const SwampZone *terrainZones(int &count)
{
   count = static_cast<int>(sizeof(kZones) / sizeof(kZones[0]));
   return kZones;
}

float Terrain::trailCenterX(float z)
{
   float d = z - kSpawnZ;
   return 7.0f * std::sin(d * 0.032f) + 3.0f * std::sin(d * 0.071f);
}

float Terrain::rawHeight(float x, float z)
{
   // Lagodne wzgorza + niskie faldy bagienne.
   float h = 0.18f
           + 1.10f * std::sin(x * 0.037f + 0.6f) * std::cos(z * 0.028f - 0.3f)
           + 0.65f * std::sin(x * 0.071f + z * 0.048f + 1.2f)
           + 0.30f * std::sin(x * 0.160f - z * 0.130f + 0.7f)
           + 0.35f * std::sin(z * 0.017f + 0.2f);

   // Wzgorza na obrzezach zamykaja doline.
   float edgeDist = std::min(std::min(x - kMinX, kMaxX - x), std::min(z - kMinZ, kMaxZ - z));
   float rim = 1.0f - smoothstepf(10.0f, 52.0f, edgeDist);
   h += rim * (3.4f + 1.2f * std::sin(x * 0.061f) * std::cos(z * 0.047f));

   // Lekkie wglebienie blotnistego traktu.
   float trail = std::fabs(x - trailCenterX(z)) + 0.55f * std::sin(z * 0.17f + 0.4f);
   h -= 0.22f * smoothstepf(5.0f, 1.1f, trail);

   // Strefy glebokiego blota i kaluz (wygladzone niecki).
   int zoneCount = 0;
   const SwampZone *zones = terrainZones(zoneCount);
   for (int i = 0; i < zoneCount; ++i) {
      float k = zoneInfluence(x, z, zones[i]);
      h -= zones[i].depth * k;
   }

   // Rzeka poprzeczna pod mostem (w okolicy traktu).
   float riverDz = std::fabs(z - kRiverZ);
   float riverDx = std::fabs(x - trailCenterX(kRiverZ));
   float river = (1.0f - smoothstepf(5.0f, 12.0f, riverDz))
               * (1.0f - smoothstepf(20.0f, 31.0f, riverDx));
   h -= kRiverDepth * river;

   // Plaski plac startowy.
   float sdx = x - kSpawnX;
   float sdz = z - kSpawnZ;
   float spawnK = smoothstepf(7.0f, 23.0f, std::sqrt(sdx * sdx + sdz * sdz));
   h = lerpf(kSpawnY, h, spawnK);

   // Plac bazy polnocnej.
   float bdx = x - baseX();
   float bdz = z - kBaseZ;
   float baseK = smoothstepf(11.0f, 27.0f, std::sqrt(bdx * bdx + bdz * bdz));
   h = lerpf(kBaseY, h, baseK);

   return h;
}

float Terrain::zoneWaterY(const SwampZone &zone)
{
   // Srodek niecki jest o depth nizej; tafla wody lezy 0.35*depth pod brzegiem.
   return rawHeight(trailCenterX(zone.z), zone.z) + zone.depth * 0.65f;
}

Terrain::Terrain() = default;

float Terrain::heightAt(float x, float z) const
{
   return rawHeight(x, z);
}

Vec3 Terrain::normalAt(float x, float z) const
{
   const float e = 0.65f;
   float hl = heightAt(x - e, z);
   float hr = heightAt(x + e, z);
   float hd = heightAt(x, z - e);
   float hu = heightAt(x, z + e);
   return normalize(Vec3{hl - hr, 2.0f * e, hd - hu});
}

Vec3 Terrain::colorAt(float x, float z, float h, float normalY)
{
   float pathDist = std::fabs(x - trailCenterX(z));
   float bump = 0.55f * std::sin(z * 0.31f + 0.2f) * std::sin(x * 0.27f + z * 0.11f);
   float trail = smoothstepf(4.8f, 1.0f, pathDist + bump);

   float n = 0.5f + 0.5f * std::sin(x * 0.21f + z * 0.17f + 1.7f) * std::cos(x * 0.13f - z * 0.23f);
   float n2 = 0.5f + 0.5f * std::sin(x * 0.47f - z * 0.39f + 0.4f);
   Vec3 grass = lerp(Vec3{0.100f, 0.170f, 0.078f}, Vec3{0.265f, 0.315f, 0.135f},
                     clampf(n * 0.72f + n2 * 0.28f, 0.0f, 1.0f));

   float low = smoothstepf(-0.2f, -1.8f, h);
   Vec3 mud = lerp(Vec3{0.235f, 0.145f, 0.082f}, Vec3{0.105f, 0.073f, 0.048f}, low);
   Vec3 col = lerp(grass, mud, trail * 0.94f);
   col = lerp(col, Vec3{0.080f, 0.125f, 0.085f}, low * 0.65f);

   // Ciemne dno rzeki i niecek.
   float river = (1.0f - smoothstepf(4.0f, 12.0f, std::fabs(z - kRiverZ)))
               * (1.0f - smoothstepf(16.0f, 30.0f, std::fabs(x - trailCenterX(kRiverZ))));
   col = lerp(col, Vec3{0.055f, 0.085f, 0.070f}, river * 0.70f);

   int zoneCount = 0;
   const SwampZone *zones = terrainZones(zoneCount);
   for (int i = 0; i < zoneCount; ++i) {
      float k = zoneInfluence(x, z, zones[i]);
      col = lerp(col, Vec3{0.070f, 0.055f, 0.040f}, k * 0.72f * zones[i].mud);
   }

   float high = smoothstepf(3.6f, 6.0f, h);
   col = lerp(col, Vec3{0.285f, 0.290f, 0.205f}, high * 0.62f);

   float slope = 1.0f - clampf(normalY, 0.0f, 1.0f);
   col = lerp(col, Vec3{0.21f, 0.19f, 0.15f}, smoothstepf(0.12f, 0.34f, slope) * 0.55f);
   return col;
}

void Terrain::buildMesh(Mesh3D &mesh) const
{
   mesh.vertices.clear();
   mesh.indices.clear();
   mesh.vertices.reserve(static_cast<size_t>(kSideX) * kSideZ);
   mesh.indices.reserve(static_cast<size_t>(kCellsX) * kCellsZ * 6);

   for (int j = 0; j < kSideZ; ++j) {
      float z = kMinZ + static_cast<float>(j) * kCellZ;
      for (int i = 0; i < kSideX; ++i) {
         float x = kMinX + static_cast<float>(i) * kCellX;
         float h = heightAt(x, z);
         Vec3 n = normalAt(x, z);
         Vec3 c = colorAt(x, z, h, n.y);
         SceneVertex vtx{};
         vtx.px = x; vtx.py = h; vtx.pz = z;
         vtx.nx = n.x; vtx.ny = n.y; vtx.nz = n.z;
         vtx.r = c.x; vtx.g = c.y; vtx.b = c.z;
         vtx.u = static_cast<float>(i) / static_cast<float>(kCellsX);
         vtx.v = static_cast<float>(j) / static_cast<float>(kCellsZ);
         mesh.vertices.push_back(vtx);
      }
   }

   for (int j = 0; j < kCellsZ; ++j) {
      for (int i = 0; i < kCellsX; ++i) {
         uint16_t a = static_cast<uint16_t>(j * kSideX + i);
         uint16_t b = static_cast<uint16_t>((j + 1) * kSideX + i);
         uint16_t c = static_cast<uint16_t>((j + 1) * kSideX + i + 1);
         uint16_t d = static_cast<uint16_t>(j * kSideX + i + 1);
         mesh.indices.push_back(a);
         mesh.indices.push_back(b);
         mesh.indices.push_back(c);
         mesh.indices.push_back(a);
         mesh.indices.push_back(c);
         mesh.indices.push_back(d);
      }
   }
}

} // namespace swampu
