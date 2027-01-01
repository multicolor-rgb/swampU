#include "overlay_ui.hpp"

#include <cmath>
#include <cstdio>

#include "ui_draw.hpp"

namespace swampu
{
namespace
{

void formatTime(float seconds, char *buf, size_t n)
{
   if (!std::isfinite(seconds) || seconds < 0.0f) seconds = 0.0f;
   const int totalMinutes = static_cast<int>(seconds / 60.0f);
   const float secs = seconds - static_cast<float>(totalMinutes) * 60.0f;
   std::snprintf(buf, n, "%02d:%04.1f", totalMinutes, static_cast<double>(secs));
}

float pulse(float time, float speed, float lo, float hi)
{
   const float s = 0.5f + 0.5f * std::sin(time * speed);
   return lerpf(lo, hi, s);
}

} // namespace

void OverlayUi::buildTitleTV(float time, std::vector<UIVertex> &out) const
{
   out.clear();
   UiDraw ui(out, kTvWidth, kTvHeight, kMaxVertices, kTvWidth, kTvHeight);

   // Delikatne przyciemnienie gornej i dolnej strefy, by napisy byly czytelne.
   ui.addRect(0.0f, 0.0f, 1280.0f, 720.0f, UiColor{0.0f, 0.0f, 0.0f, 0.10f});
   ui.addRect(0.0f, 0.0f, 1280.0f, 120.0f, uiAlpha(kUiBg, 0.50f));
   ui.addRect(0.0f, 560.0f, 1280.0f, 720.0f, uiAlpha(kUiBg, 0.62f));

   // Napis SwampU z cieniem.
   ui.addText("SwampU", 647.0f, 127.0f, 10, uiAlpha(kUiDark, 0.80f), UiDraw::AlignCenter);
   ui.addText("SwampU", 640.0f, 120.0f, 10, kUiCream, UiDraw::AlignCenter);
   ui.addRect(430.0f, 240.0f, 850.0f, 245.0f, kUiAccent);
   ui.addRect(470.0f, 252.0f, 810.0f, 254.0f, uiAlpha(kUiBorder, 0.85f));
   ui.addText("WYJEDŹ Z BAGIEN", 640.0f, 270.0f, 3, kUiAccent, UiDraw::AlignCenter);
   ui.addText("TERENOWA GRA BAGIENNA", 640.0f, 322.0f, 1, kUiMuted, UiDraw::AlignCenter);

   // Panel z podpowiedzia startu.
   const float p = pulse(time, 4.2f, 0.0f, 1.0f);
   ui.addRect(330.0f, 566.0f, 950.0f, 656.0f, uiAlpha(kUiPanel, 0.88f));
   ui.addFrame(330.0f, 566.0f, 950.0f, 656.0f, 2.0f,
               uiAlpha(kUiAccent, 0.55f + 0.45f * p));
   ui.addText("Naciśnij A aby rozpocząć", 640.0f, 582.0f, 3,
              uiAlpha(kUiCream, 0.68f + 0.32f * p), UiDraw::AlignCenter);
   ui.addText("A / DOTYK: START MISJI", 640.0f, 626.0f, 1, kUiMuted, UiDraw::AlignCenter);

   ui.addText("SWAMPU // ETAP 5", 1250.0f, 688.0f, 1, uiAlpha(kUiMuted, 0.75f),
              UiDraw::AlignRight);
}

void OverlayUi::buildTitleDRC(float time, std::vector<UIVertex> &out) const
{
   out.clear();
   UiDraw ui(out, kDrcWidth, kDrcHeight, kMaxVertices, kDrcWidth, kDrcHeight);

   // Tlo i rama.
   ui.addRect(0.0f, 0.0f, 854.0f, 480.0f, kUiBg);
   ui.addRect(0.0f, 0.0f, 854.0f, 10.0f, kUiAccent);
   ui.addRect(0.0f, 470.0f, 854.0f, 480.0f, uiAlpha(kUiBorder, 0.75f));
   ui.addRect(40.0f, 34.0f, 814.0f, 36.0f, uiAlpha(kUiBorder, 0.7f));

   // Tytul.
   ui.addText("SwampU", 430.0f, 68.0f, 8, uiAlpha(kUiDark, 0.80f), UiDraw::AlignCenter);
   ui.addText("SwampU", 427.0f, 64.0f, 8, kUiCream, UiDraw::AlignCenter);
   ui.addRect(180.0f, 152.0f, 674.0f, 155.0f, kUiAccent);
   ui.addText("WYJEDŹ Z BAGIEN", 427.0f, 166.0f, 2, kUiAccent, UiDraw::AlignCenter);

   // Obszar dotyku / podpowiedz.
   const float p = pulse(time, 4.2f, 0.0f, 1.0f);
   ui.addRect(78.0f, 218.0f, 776.0f, 316.0f, uiAlpha(kUiPanel, 0.94f));
   ui.addFrame(78.0f, 218.0f, 776.0f, 316.0f, 2.0f,
               uiAlpha(kUiAccent, 0.55f + 0.45f * p));
   ui.addText("DOTKNIJ ABY ROZPOCZĄĆ", 427.0f, 234.0f, 3,
              uiAlpha(kUiCream, 0.68f + 0.32f * p), UiDraw::AlignCenter);
   ui.addText("lub naciśnij A na padzie", 427.0f, 282.0f, 2, kUiMuted,
              UiDraw::AlignCenter);

   // Krotka sciaga sterowania.
   ui.addRect(78.0f, 338.0f, 776.0f, 446.0f, kUiPanel);
   ui.addFrame(78.0f, 338.0f, 776.0f, 446.0f, 1.0f, kUiBorder);
   ui.addText("STEROWANIE", 427.0f, 346.0f, 1, kUiAccent, UiDraw::AlignCenter);
   ui.addText("LEWY DRYŻEK: GAZ / HAMULEC / SKRĘT", 427.0f, 368.0f, 1, kUiCream,
              UiDraw::AlignCenter);
   ui.addText("X: NAPĘD 4X4/2WD   Y: BLOKADA DYF.   R: REDUKTOR 1-L", 427.0f, 388.0f, 1,
              kUiMuted, UiDraw::AlignCenter);
   ui.addText("ZR / ZL: WYCIĄGARKA   A: RESET POJAZDU", 427.0f, 408.0f, 1, kUiMuted,
              UiDraw::AlignCenter);
   ui.addText("CEL: DOWIEŹ ŁADUNEK DO BAZY PÓŁNOCNEJ", 427.0f, 428.0f, 1, kUiOrange,
              UiDraw::AlignCenter);
}

void OverlayUi::buildCompleteTV(float missionTime, const Vehicle &vehicle, float time,
                                std::vector<UIVertex> &out) const
{
   out.clear();
   UiDraw ui(out, kTvWidth, kTvHeight, kMaxVertices, kTvWidth, kTvHeight);

   ui.addRect(0.0f, 0.0f, 1280.0f, 720.0f, UiColor{0.0f, 0.015f, 0.012f, 0.62f});

   const float x0 = 270.0f, y0 = 104.0f, x1 = 1010.0f, y1 = 626.0f;
   ui.addRect(x0, y0, x1, y1, uiAlpha(kUiPanel, 0.96f));
   ui.addFrame(x0, y0, x1, y1, 2.5f, kUiAccent);
   ui.addFrame(x0 + 6.0f, y0 + 6.0f, x1 - 6.0f, y1 - 6.0f, 1.0f,
               uiAlpha(kUiBorder, 0.65f));

   ui.addText("MISJA UKOŃCZONA", 640.0f, 138.0f, 5, kUiCream, UiDraw::AlignCenter);
   ui.addRect(400.0f, 204.0f, 880.0f, 207.0f, kUiAccent);

   ui.addText("CZAS PRZEJAZDU", 640.0f, 228.0f, 2, kUiMuted, UiDraw::AlignCenter);
   char timeBuf[32];
   formatTime(missionTime, timeBuf, sizeof(timeBuf));
   ui.addText(timeBuf, 640.0f, 258.0f, 7, kUiAccent, UiDraw::AlignCenter);

   ui.addRect(360.0f, 344.0f, 920.0f, 346.0f, uiAlpha(kUiBorder, 0.65f));
   ui.addText("ŁADUNEK DOSTARCZONY DO BAZY PÓŁNOCNEJ", 640.0f, 362.0f, 2, kUiGreen,
              UiDraw::AlignCenter);

   const VehiclePhysics &phys = vehicle.physics();
   char cargo[96];
   std::snprintf(cargo, sizeof(cargo), "Drewno %d/%d, Skrzynki %d/%d",
                 phys.cargoLogs(), 4, phys.cargoCrates(), 2);
   ui.addText(cargo, 640.0f, 400.0f, 2, kUiCream, UiDraw::AlignCenter);
   std::snprintf(cargo, sizeof(cargo), "Narzędzia %d/%d", phys.cargoToolbox(), 1);
   ui.addText(cargo, 640.0f, 430.0f, 2, kUiCream, UiDraw::AlignCenter);

   const float p = pulse(time, 4.2f, 0.0f, 1.0f);
   ui.addRect(340.0f, 512.0f, 940.0f, 580.0f, kUiPanelLight);
   ui.addFrame(340.0f, 512.0f, 940.0f, 580.0f, 2.0f,
               uiAlpha(kUiAccent, 0.55f + 0.45f * p));
   ui.addText("Naciśnij A aby zagrać ponownie", 640.0f, 528.0f, 3,
              uiAlpha(kUiCream, 0.68f + 0.32f * p), UiDraw::AlignCenter);
   ui.addText("A / DOTYK: RESTART MISJI", 640.0f, 588.0f, 1, kUiMuted,
              UiDraw::AlignCenter);

   ui.addText("SWAMPU // MISJA UKOŃCZONA", 1250.0f, 690.0f, 1,
              uiAlpha(kUiMuted, 0.75f), UiDraw::AlignRight);
}

void OverlayUi::buildCompleteDRC(float missionTime, const Vehicle &vehicle, float time,
                                 std::vector<UIVertex> &out) const
{
   out.clear();
   UiDraw ui(out, kDrcWidth, kDrcHeight, kMaxVertices, kDrcWidth, kDrcHeight);

   ui.addRect(0.0f, 0.0f, 854.0f, 480.0f, kUiBg);
   ui.addRect(0.0f, 0.0f, 854.0f, 10.0f, kUiAccent);

   const float x0 = 24.0f, y0 = 24.0f, x1 = 830.0f, y1 = 456.0f;
   ui.addRect(x0, y0, x1, y1, kUiPanel);
   ui.addFrame(x0, y0, x1, y1, 2.0f, kUiAccent);

   ui.addText("MISJA UKOŃCZONA", 427.0f, 50.0f, 4, kUiCream, UiDraw::AlignCenter);
   ui.addRect(170.0f, 100.0f, 684.0f, 103.0f, kUiAccent);

   ui.addText("CZAS PRZEJAZDU", 427.0f, 120.0f, 2, kUiMuted, UiDraw::AlignCenter);
   char timeBuf[32];
   formatTime(missionTime, timeBuf, sizeof(timeBuf));
   ui.addText(timeBuf, 427.0f, 148.0f, 6, kUiAccent, UiDraw::AlignCenter);

   ui.addText("ŁADUNEK DOSTARCZONY", 427.0f, 226.0f, 2, kUiGreen, UiDraw::AlignCenter);
   const VehiclePhysics &phys = vehicle.physics();
   char cargo[96];
   std::snprintf(cargo, sizeof(cargo), "Drewno %d/%d  |  Skrzynki %d/%d  |  Narzędzia %d/%d",
                 phys.cargoLogs(), 4, phys.cargoCrates(), 2, phys.cargoToolbox(), 1);
   ui.addText(cargo, 427.0f, 256.0f, 2, kUiCream, UiDraw::AlignCenter);
   ui.addText("BAZA PÓŁNOCNA", 427.0f, 288.0f, 1, kUiMuted, UiDraw::AlignCenter);

   const float p = pulse(time, 4.2f, 0.0f, 1.0f);
   ui.addRect(60.0f, 322.0f, 794.0f, 404.0f, kUiPanelLight);
   ui.addFrame(60.0f, 322.0f, 794.0f, 404.0f, 2.0f,
               uiAlpha(kUiAccent, 0.55f + 0.45f * p));
   ui.addText("DOTKNIJ ABY ZAGRAĆ PONOWNIE", 427.0f, 338.0f, 3,
              uiAlpha(kUiCream, 0.68f + 0.32f * p), UiDraw::AlignCenter);
   ui.addText("lub naciśnij A na padzie", 427.0f, 378.0f, 2, kUiMuted,
              UiDraw::AlignCenter);

   ui.addText("SWAMPU // KONIEC MISJI", 427.0f, 432.0f, 1, kUiMuted,
              UiDraw::AlignCenter);
}

} // namespace swampu
