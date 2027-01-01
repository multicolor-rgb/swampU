#pragma once
// ============================================================================
//  SwampU — poziom bagienny: strefy podloza, most, drzewa (wyciagarka),
//  trzciny, baza polnocna i proceduralne siatki statyczne.
// ============================================================================
#include <vector>

#include "math.hpp"
#include "terrain.hpp"
#include "vertex.hpp"

namespace swampu
{

struct SurfaceInfo
{
   float height = 0.0f;
   Vec3 normal{0.0f, 1.0f, 0.0f};
   float mud = 0.0f;   // 0..1 (trwale strefy; mudmapa dodawana w fizyce)
   float water = 0.0f; // 0..1
   bool bridge = false;
};

struct TreeAnchor
{
   Vec3 base;
   Vec3 anchor;
   float radius = 0.35f;
};

class Level
{
public:
   explicit Level(const Terrain &terrain);

   SurfaceInfo surfaceAt(float x, float z) const;

   const std::vector<TreeAnchor> &trees() const { return trees_; }
   Vec3 startPoint() const;
   Vec3 basePoint() const;
   Vec3 basePosition() const { return Vec3{Terrain::baseX(), Terrain::kBaseY, Terrain::kBaseZ}; }
   float riverLevel() const { return riverLevel_; }
   float bridgeY() const { return bridgeY_; }
   bool onBridge(float x, float z, float *height = nullptr) const;

   void buildProps(Mesh3D &mesh) const;
   void buildBridge(Mesh3D &mesh) const;
   void buildWater(Mesh3D &mesh) const;

private:
   const Terrain &terrain_;
   float riverLevel_ = 0.0f;
   float bridgeY_ = 0.0f;
   float bridgeCenterX_ = 0.0f;
   float bridgeZ0_ = -123.0f;
   float bridgeZ1_ = -101.0f;
   float bridgeHalfWidth_ = 2.65f;
   std::vector<TreeAnchor> trees_;
};

} // namespace swampu
