#pragma once
// ============================================================================
//  SwampU — polski HUD 2D na telewizorze (1280x720, skalowany do TV):
//  cel + ladunek (lewy gorny), kompas (gora srodek), tryby + podpowiedzi
//  (lewy dolny) oraz analogowy obrotomierz z predkoscia i biegiem
//  (prawy dolny). Rysowany tym samym shaderem ui.gsh co UI GamePada.
// ============================================================================
#include <cstddef>
#include <vector>

#include "drc_ui.hpp"
#include "vehicle.hpp"
#include "vertex.hpp"

namespace swampu
{

class TvHud
{
public:
   static constexpr int kDesignWidth = 1280;
   static constexpr int kDesignHeight = 720;
   static constexpr size_t kMaxVertices = 64000;

   void build(const Vehicle &vehicle, const UiTelemetry &telemetry,
              float distanceToBase, std::vector<UIVertex> &out) const;
};

} // namespace swampu
