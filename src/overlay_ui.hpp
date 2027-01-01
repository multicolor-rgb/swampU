#pragma once
// ============================================================================
//  SwampU — nakladki 2D pelnoekranowe: Title Screen (TV + DRC) oraz ekran
//  ukonczenia misji. Rysowane przez UiDraw (ten sam shader ui.gsh).
// ============================================================================
#include <cstddef>
#include <vector>

#include "vehicle.hpp"
#include "vertex.hpp"

namespace swampu
{

class OverlayUi
{
public:
   static constexpr int kTvWidth = 1280;
   static constexpr int kTvHeight = 720;
   static constexpr int kDrcWidth = 854;
   static constexpr int kDrcHeight = 480;
   static constexpr size_t kMaxVertices = 64000;

   void buildTitleTV(float time, std::vector<UIVertex> &out) const;
   void buildTitleDRC(float time, std::vector<UIVertex> &out) const;

   void buildCompleteTV(float missionTime, const Vehicle &vehicle, float time,
                        std::vector<UIVertex> &out) const;
   void buildCompleteDRC(float missionTime, const Vehicle &vehicle, float time,
                         std::vector<UIVertex> &out) const;
};

} // namespace swampu
