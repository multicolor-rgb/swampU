#pragma once
// ============================================================================
//  SwampU — proceduralny teren bagienny (heightmap analityczny).
//  Swiat 384 x 384 m: Start (z=18) -> Baza Polnocna (z=-282), ~300 m trasy.
// ============================================================================
#include <vector>

#include "math.hpp"
#include "vertex.hpp"

namespace swampu
{

// Strefa bagienna na trakcie. x wynika z trailCenterX(z).
struct SwampZone
{
   float z;
   float rx;
   float rz;
   float depth;
   float mud;
   float water;
};

const SwampZone *terrainZones(int &count);

class Terrain
{
public:
   static constexpr int kCells = 160;
   static constexpr int kCellsX = kCells;
   static constexpr int kCellsZ = kCells;
   static constexpr int kSideX = kCellsX + 1;
   static constexpr int kSideZ = kCellsZ + 1;
   static constexpr float kSize = 384.0f;
   static constexpr float kHalf = kSize * 0.5f;
   static constexpr float kMinX = -kHalf;
   static constexpr float kMaxX = kHalf;
   static constexpr float kCenterZ = -148.0f;
   static constexpr float kMinZ = kCenterZ - kHalf;
   static constexpr float kMaxZ = kCenterZ + kHalf;
   static constexpr float kCellX = kSize / static_cast<float>(kCellsX);
   static constexpr float kCellZ = kSize / static_cast<float>(kCellsZ);
   static constexpr float kSpawnX = 0.0f;
   static constexpr float kSpawnZ = 18.0f;
   static constexpr float kSpawnY = 0.40f;
   static constexpr float kBaseZ = -282.0f;
   static constexpr float kBaseY = 0.60f;
   static constexpr float kRiverZ = -112.0f;
   static constexpr float kRiverHalfWidth = 17.0f;
   static constexpr float kRiverDepth = 2.35f;
   static constexpr float kSoftLimitX = 164.0f;
   static constexpr float kSoftLimitZMin = -318.0f;
   static constexpr float kSoftLimitZMax = 30.0f;

   Terrain();

   // Wysokosc terenu (analitycznie, z wygladzonym dnem stref i rzeki).
   float heightAt(float x, float z) const;

   // Normalna terenu (do orientacji pojazdu i mapy).
   Vec3 normalAt(float x, float z) const;

   // Siatka 161x161 wierzcholkow + 51200 trojkatow (indeksy uint16).
   void buildMesh(Mesh3D &mesh) const;

   // Srodek blotnistego traktu wzdluz osi Z.
   static float trailCenterX(float z);
   static float baseX() { return trailCenterX(kBaseZ); }

   static float worldU(float x) { return (x - kMinX) / kSize; }
   static float worldV(float z) { return (z - kMinZ) / kSize; }
   static bool inWorld(float x, float z) { return x >= kMinX && x <= kMaxX && z >= kMinZ && z <= kMaxZ; }

   static float rawHeight(float x, float z);
   static float zoneWaterY(const SwampZone &zone);

private:
   static Vec3 colorAt(float x, float z, float h, float normalY);
};

} // namespace swampu
