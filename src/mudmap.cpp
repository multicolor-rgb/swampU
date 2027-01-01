#include "mudmap.hpp"

#include <algorithm>
#include <cmath>

#include "terrain.hpp"

namespace swampu
{

MudMap::MudMap()
{
   values_.assign(static_cast<size_t>(kRes) * kRes, 0.0f);
   pixels_.assign(static_cast<size_t>(kRes) * kRes, 0);
}

void MudMap::clear()
{
   std::fill(values_.begin(), values_.end(), 0.0f);
   std::fill(pixels_.begin(), pixels_.end(), 0);
   dirty_ = true;
}

float MudMap::sample(float worldX, float worldZ) const
{
   float fx = clampf((worldX - Terrain::kMinX) / Terrain::kSize, 0.0f, 1.0f) * (kRes - 1);
   float fz = clampf((worldZ - Terrain::kMinZ) / Terrain::kSize, 0.0f, 1.0f) * (kRes - 1);
   int x0 = static_cast<int>(fx);
   int z0 = static_cast<int>(fz);
   int x1 = std::min(x0 + 1, kRes - 1);
   int z1 = std::min(z0 + 1, kRes - 1);
   float tx = fx - static_cast<float>(x0);
   float tz = fz - static_cast<float>(z0);
   auto at = [&](int x, int z) {
      return values_[static_cast<size_t>(z) * kRes + x];
   };
   float a = lerpf(at(x0, z0), at(x1, z0), tx);
   float b = lerpf(at(x0, z1), at(x1, z1), tx);
   return lerpf(a, b, tz);
}

void MudMap::stamp(float worldX, float worldZ, float radius, float amount)
{
   if (amount <= 0.0f || radius <= 0.0f) return;
   if (worldX < Terrain::kMinX || worldX > Terrain::kMaxX ||
       worldZ < Terrain::kMinZ || worldZ > Terrain::kMaxZ) return;

   float scale = static_cast<float>(kRes) / Terrain::kSize;
   float cx = (worldX - Terrain::kMinX) * scale;
   float cz = (worldZ - Terrain::kMinZ) * scale;
   float pr = std::max(radius * scale, 0.75f);
   int x0 = std::max(0, static_cast<int>(std::floor(cx - pr)));
   int x1 = std::min(kRes - 1, static_cast<int>(std::ceil(cx + pr)));
   int z0 = std::max(0, static_cast<int>(std::floor(cz - pr)));
   int z1 = std::min(kRes - 1, static_cast<int>(std::ceil(cz + pr)));
   amount = clampf(amount, 0.0f, 1.0f);

   for (int z = z0; z <= z1; ++z) {
      for (int x = x0; x <= x1; ++x) {
         float dx = (static_cast<float>(x) + 0.5f - cx) / pr;
         float dz = (static_cast<float>(z) + 0.5f - cz) / pr;
         float r = std::sqrt(dx * dx + dz * dz);
         if (r >= 1.0f) continue;
         float falloff = 1.0f - smoothstepf(0.25f, 1.0f, r);
         float value = amount * falloff;
         size_t index = static_cast<size_t>(z) * kRes + x;
         float old = values_[index];
         float next = std::min(1.0f, std::max(old, old + value * (1.0f - old * 0.55f)));
         values_[index] = next;
         uint8_t &pixel = pixels_[index];
         uint8_t packed = static_cast<uint8_t>(clampf(next * 255.0f, 0.0f, 255.0f));
         if (packed != pixel) {
            pixel = packed;
            dirty_ = true;
         }
      }
   }
}

void MudMap::stampDirectional(float worldX, float worldZ, float dirX, float dirZ, float halfLength,
                              float radius, float amount)
{
   int steps = std::max(1, static_cast<int>(std::ceil(halfLength / std::max(radius * 0.55f, 0.25f))));
   for (int i = -steps; i <= steps; ++i) {
      float t = static_cast<float>(i) / static_cast<float>(steps) * halfLength;
      stamp(worldX + dirX * t, worldZ + dirZ * t, radius, amount * (1.0f - 0.35f * std::fabs(static_cast<float>(i) / steps)));
   }
}

} // namespace swampu
