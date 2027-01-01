#pragma once
// ============================================================================
//  SwampU — trwala mapa blota/kolein (R8, 512x512) pokrywajaca caly swiat.
// ============================================================================
#include <cstdint>
#include <vector>

namespace swampu
{

class MudMap
{
public:
   static constexpr int kRes = 512;

   MudMap();

   void clear();
   float sample(float worldX, float worldZ) const;

   // Odcisk kola: amount 0..1, promien w metrach.
   void stamp(float worldX, float worldZ, float radius, float amount);
   void stampDirectional(float worldX, float worldZ, float dirX, float dirZ, float halfLength,
                         float radius, float amount);

   const uint8_t *data() const { return pixels_.data(); }
   uint8_t *mutableData() { return pixels_.data(); }

   bool dirty() const { return dirty_; }
   void clearDirty() { dirty_ = false; }

private:
   std::vector<float> values_;
   std::vector<uint8_t> pixels_;
   bool dirty_ = false;
};

} // namespace swampu
