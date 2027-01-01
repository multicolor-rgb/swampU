#include "tv_hud.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "ui_draw.hpp"

namespace swampu
{
namespace
{

const char *compass8(float heading)
{
   static const char *kDirs[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
   const int idx = static_cast<int>((heading + 22.5f) / 45.0f) & 7;
   return kDirs[idx];
}

float wrapDelta(float deg)
{
   float d = std::fmod(deg + 540.0f, 360.0f) - 180.0f;
   if (d < -180.0f) d += 360.0f;
   return d;
}

void gearString(const Vehicle &vehicle, char *buf, size_t n)
{
   const float kmh = std::fabs(vehicle.speed()) * 3.6f;
   if (kmh < 1.5f) {
      std::snprintf(buf, n, "N");
   } else if (vehicle.lowRange()) {
      if (kmh < 12.0f) std::snprintf(buf, n, "1L");
      else if (kmh < 22.0f) std::snprintf(buf, n, "2L");
      else std::snprintf(buf, n, "3L");
   } else if (kmh < 18.0f) {
      std::snprintf(buf, n, "1");
   } else if (kmh < 38.0f) {
      std::snprintf(buf, n, "2");
   } else if (kmh < 62.0f) {
      std::snprintf(buf, n, "3");
   } else {
      std::snprintf(buf, n, "4");
   }
}

void panel(UiDraw &ui, float x0, float y0, float x1, float y1)
{
   ui.addRect(x0, y0, x1, y1, uiAlpha(kUiPanel, 0.78f));
   ui.addFrame(x0, y0, x1, y1, 1.5f, uiAlpha(kUiBorder, 0.95f));
}

void formatTime(float seconds, char *buf, size_t n)
{
   if (!std::isfinite(seconds) || seconds < 0.0f) seconds = 0.0f;
   const int totalMinutes = static_cast<int>(seconds / 60.0f);
   const float secs = seconds - static_cast<float>(totalMinutes) * 60.0f;
   std::snprintf(buf, n, "%02d:%04.1f", totalMinutes, static_cast<double>(secs));
}

} // namespace

void TvHud::build(const Vehicle &vehicle, const UiTelemetry &telemetry,
                  float distanceToBase, std::vector<UIVertex> &out) const
{
   out.clear();
   UiDraw ui(out, kDesignWidth, kDesignHeight, kMaxVertices, kDesignWidth, kDesignHeight);

   char line[96];
   const float yaw = vehicle.yaw();
   const float heading = std::fmod(-yaw * 180.0f / kPi + 720.0f, 360.0f);
   const float speedKmh = std::fabs(vehicle.speed()) * 3.6f;
   const float rpm = vehicle.rpm();
   char gear[8];
   gearString(vehicle, gear, sizeof(gear));

   // --- Lewy gorny rog: cel + ladunek -------------------------------------
   panel(ui, 24.0f, 18.0f, 488.0f, 126.0f);
   std::snprintf(line, sizeof(line), "CEL: Baza Północna (%03.0fm)",
                 static_cast<double>(clampf(distanceToBase, 0.0f, 999.0f)));
   ui.addText(line, 38.0f, 28.0f, 2, kUiCream);

   const VehiclePhysics &phys = vehicle.physics();
   std::snprintf(line, sizeof(line), "ŁADUNEK: Drewno %d/%d,", phys.cargoLogs(), 4);
   ui.addText(line, 38.0f, 60.0f, 2, kUiAccent);
   std::snprintf(line, sizeof(line), "Skrzynki %d/%d, Narzędzia %d/%d",
                 phys.cargoCrates(), 2, phys.cargoToolbox(), 1);
   ui.addText(line, 38.0f, 88.0f, 2, kUiCream);

   // --- Gora srodek: kompas ----------------------------------------------
   panel(ui, 500.0f, 18.0f, 780.0f, 126.0f);
   const float ccx = 640.0f;
   std::snprintf(line, sizeof(line), "%s %03.0f", compass8(heading),
                 static_cast<double>(heading));
   ui.addText(line, ccx, 28.0f, 2, kUiCream, UiDraw::AlignCenter);

   const float ribbonY = 80.0f;
   const float halfRibbon = 104.0f;
   const float degSpan = 55.0f;
   ui.addRect(ccx - halfRibbon, ribbonY - 1.0f, ccx + halfRibbon, ribbonY + 1.0f,
              uiAlpha(kUiBorder, 1.0f));

   // Podzialka co 15 stopni.
   for (int deg = 0; deg < 360; deg += 15) {
      const float delta = wrapDelta(static_cast<float>(deg) - heading);
      if (std::fabs(delta) > degSpan) continue;
      const float px = ccx + (delta / degSpan) * halfRibbon;
      const float fade = 1.0f - smoothstepf(40.0f, degSpan, std::fabs(delta));
      const bool major = (deg % 45) == 0;
      const float len = major ? 11.0f : 6.0f;
      ui.addLine(px, ribbonY, px, ribbonY + len, major ? 2.0f : 1.5f,
                 uiAlpha(kUiCream, 0.35f + fade * 0.55f));
   }

   // Litery kierunkow (N / NE / E / ...).
   static const char *kDirs[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
   for (int i = 0; i < 8; ++i) {
      const float delta = wrapDelta(static_cast<float>(i * 45) - heading);
      if (std::fabs(delta) > degSpan) continue;
      const float px = ccx + (delta / degSpan) * halfRibbon;
      const float fade = 1.0f - smoothstepf(38.0f, degSpan, std::fabs(delta));
      if (fade <= 0.02f) continue;
      const UiColor col = (i % 2 == 0) ? kUiCream : kUiAccent;
      ui.addText(kDirs[i], px, 54.0f, 1, uiAlpha(col, 0.30f + fade * 0.70f), UiDraw::AlignCenter);
   }

   // Stala wskazowka na srodku tasmy.
   ui.addTriangle(ccx - 6.0f, ribbonY + 15.0f, ccx + 6.0f, ribbonY + 15.0f,
                  ccx, ribbonY + 3.0f, kUiAccent);

   // --- Prawy gorny rog: czas misji + status dowozu -----------------------
   panel(ui, 920.0f, 18.0f, 1256.0f, 126.0f);
   ui.addText("CZAS MISJI", 936.0f, 28.0f, 1, kUiAccent);
   char timeBuf[32];
   formatTime(telemetry.missionTime, timeBuf, sizeof(timeBuf));
   ui.addText(timeBuf, 936.0f, 44.0f, 4, kUiCream);

   const char *deliveryText = "DOSTAWA: DOJEDŹ DO BAZY";
   UiColor deliveryCol = kUiMuted;
   if (telemetry.deliveryReady) {
      deliveryText = "DOSTAWA: GOTOWE";
      deliveryCol = kUiGreen;
   } else if (telemetry.inBaseZone) {
      deliveryText = "DOSTAWA: ZATRZYMAJ SIĘ";
      deliveryCol = kUiOrange;
   }
   ui.addText(deliveryText, 936.0f, 92.0f, 1, deliveryCol);

   // --- Lewy dolny rog: tryby + podpowiedzi -------------------------------
   panel(ui, 24.0f, 552.0f, 564.0f, 700.0f);
   ui.addText("POJAZD // STEROWANIE", 38.0f, 560.0f, 1, kUiAccent);

   std::snprintf(line, sizeof(line), "BIEG: %s%s", vehicle.fourWD() ? "4X4" : "2WD",
                 vehicle.lowRange() ? " 1-L" : "");
   ui.addText(line, 38.0f, 576.0f, 2, vehicle.fourWD() ? kUiGreen : kUiOrange);
   ui.addText("X: 4X4/2WD  R: 1-L", 552.0f, 581.0f, 1, kUiMuted, UiDraw::AlignRight);

   std::snprintf(line, sizeof(line), "BLOKADA DYF.: %s", vehicle.diffLock() ? "TAK" : "NIE");
   ui.addText(line, 38.0f, 604.0f, 2, vehicle.diffLock() ? kUiGreen : kUiMuted);
   ui.addText("Y", 552.0f, 609.0f, 1, kUiMuted, UiDraw::AlignRight);

   if (telemetry.winchAttached) {
      std::snprintf(line, sizeof(line), "WYCIĄGARKA: %04.1fM %04.0fN",
                    static_cast<double>(telemetry.winchLength),
                    static_cast<double>(telemetry.winchTension));
      ui.addText(line, 38.0f, 632.0f, 2, telemetry.winchTension > 8000.0f ? kUiRed : kUiOrange);
   } else {
      std::snprintf(line, sizeof(line), "WYCIĄGARKA: LUZNA");
      ui.addText(line, 38.0f, 632.0f, 2, kUiMuted);
   }
   ui.addText("ZR/ZL", 552.0f, 637.0f, 1, kUiMuted, UiDraw::AlignRight);

   ui.addText("X: napęd 4x4/2wd   Y: blokada dyf.   R: reduktor 1-L",
              38.0f, 664.0f, 1, kUiMuted);
   ui.addText("ZR: zwijaj linę   ZL: luzuj linę   A: reset pojazdu",
              38.0f, 680.0f, 1, kUiMuted);

   // --- Prawy dolny rog: analogowy obrotomierz ----------------------------
   panel(ui, 900.0f, 552.0f, 1256.0f, 700.0f);
   const float gcx = 992.0f, gcy = 626.0f;
   const float aStart = radians(135.0f);
   const float sweep = radians(270.0f);
   const float rInner = 56.0f, rOuter = 66.0f;

   ui.addArc(gcx, gcy, rInner, rOuter, aStart, aStart + sweep, 48, uiAlpha(kUiDark, 1.0f));
   ui.addArc(gcx, gcy, rInner + 5.0f, rOuter + 5.0f, aStart, aStart + sweep, 48,
             uiAlpha(kUiBorder, 0.35f));

   const float rpmT = clampf(rpm / 5200.0f, 0.0f, 1.0f);
   const UiColor arcCol = rpm > 4300.0f ? kUiRed : (rpm > 3300.0f ? kUiAccent : kUiGreen);
   if (rpmT > 0.004f) {
      const int segs = std::max(2, static_cast<int>(std::ceil(48.0f * rpmT)));
      ui.addArc(gcx, gcy, rInner, rOuter, aStart, aStart + sweep * rpmT, segs, arcCol);
   }

   // Podzialka 0..5 tys. obr./min + cyfry.
   for (int i = 0; i <= 5; ++i) {
      const float t = static_cast<float>(i) * 1000.0f / 5200.0f;
      const float a = aStart + sweep * t;
      const float cs = std::cos(a), sn = std::sin(a);
      ui.addLine(gcx + cs * 46.0f, gcy + sn * 46.0f,
                 gcx + cs * 55.0f, gcy + sn * 55.0f, 2.0f, kUiCream);
      ui.addText(std::to_string(i).c_str(),
                 gcx + cs * 36.0f, gcy + sn * 36.0f - 5.0f, 1, kUiMuted, UiDraw::AlignCenter);
   }

   // Wskazowka i piasta.
   const float needleAngle = aStart + sweep * rpmT;
   const float nx = std::cos(needleAngle), ny = std::sin(needleAngle);
   ui.addLine(gcx, gcy, gcx + nx * 51.0f, gcy + ny * 51.0f, 3.5f, kUiCream);
   ui.addCircle(gcx, gcy, 7.0f, 16, kUiDark);
   ui.addCircle(gcx, gcy, 4.0f, 12, arcCol);

   // Cyfrowe odczyty po prawej stronie tarczy.
   ui.addText("RPM", 1080.0f, 562.0f, 1, kUiMuted);
   std::snprintf(line, sizeof(line), "%04.0f", static_cast<double>(rpm));
   ui.addText(line, 1080.0f, 574.0f, 2, arcCol);
   ui.addText("KM/H", 1080.0f, 606.0f, 1, kUiMuted);
   std::snprintf(line, sizeof(line), "%04.1f", static_cast<double>(speedKmh));
   ui.addText(line, 1080.0f, 618.0f, 2, kUiCream);
   std::snprintf(line, sizeof(line), "BIEG: %s", gear);
   ui.addText(line, 1080.0f, 650.0f, 2, kUiGreen);
}

} // namespace swampu
