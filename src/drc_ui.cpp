#include "drc_ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "ui_draw.hpp"

namespace swampu
{
namespace
{

struct HitRect
{
   float x0, y0, x1, y1;
   bool contains(float x, float y) const { return x >= x0 && x < x1 && y >= y0 && y < y1; }
};

// Strefy dotykowe (piksele logiczne 854x480) — wspolne dla update() i build().
constexpr HitRect kDriveHit{22.0f, 108.0f, 200.0f, 196.0f};
constexpr HitRect kDiffHit{22.0f, 208.0f, 200.0f, 282.0f};
constexpr HitRect kWinchReelHit{22.0f, 354.0f, 200.0f, 386.0f};
constexpr HitRect kWinchLooseHit{22.0f, 390.0f, 200.0f, 422.0f};

const char *compass8(float heading)
{
   static const char *kDirs[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
   int idx = static_cast<int>((heading + 22.5f) / 45.0f) & 7;
   return kDirs[idx];
}

void formatTime(float seconds, char *buf, size_t n)
{
   if (!std::isfinite(seconds) || seconds < 0.0f) seconds = 0.0f;
   const int totalMinutes = static_cast<int>(seconds / 60.0f);
   const float secs = seconds - static_cast<float>(totalMinutes) * 60.0f;
   std::snprintf(buf, n, "%02d:%04.1f", totalMinutes, static_cast<double>(secs));
}

} // namespace

DrcUi::DrcUi(const Terrain &terrain)
{
   buildMapLayer(terrain);
}

bool DrcUi::screenToMap(float sx, float sy, float &worldX, float &worldZ)
{
   if (sx < kMapX || sx >= kMapX + kMapSize || sy < kMapY || sy >= kMapY + kMapSize) return false;
   float u = (sx - kMapX) / kMapSize;
   float v = (sy - kMapY) / kMapSize;
   worldX = clampf(Terrain::kMinX + u * Terrain::kSize, Terrain::kMinX, Terrain::kMaxX);
   worldZ = clampf(Terrain::kMinZ + v * Terrain::kSize, Terrain::kMinZ, Terrain::kMaxZ);
   return true;
}

void DrcUi::worldToMap(float wx, float wz, float &sx, float &sy)
{
   sx = kMapX + ((wx - Terrain::kMinX) / Terrain::kSize) * kMapSize;
   sy = kMapY + ((wz - Terrain::kMinZ) / Terrain::kSize) * kMapSize;
}

void DrcUi::buildMapLayer(const Terrain &terrain)
{
   mapLayer_.clear();
   UiDraw ui(mapLayer_, kDrcWidth, kDrcHeight, kMaxVertices, kDrcWidth, kDrcHeight);
   constexpr int kN = 64;
   const float cell = kMapSize / static_cast<float>(kN);
   int zoneCount = 0;
   const SwampZone *zones = terrainZones(zoneCount);

   for (int j = 0; j < kN; ++j) {
      float wz0 = Terrain::kMinZ + (static_cast<float>(j) / kN) * Terrain::kSize;
      float wz1 = Terrain::kMinZ + (static_cast<float>(j + 1) / kN) * Terrain::kSize;
      float zc = (wz0 + wz1) * 0.5f;
      for (int i = 0; i < kN; ++i) {
         float wx0 = Terrain::kMinX + (static_cast<float>(i) / kN) * Terrain::kSize;
         float wx1 = Terrain::kMinX + (static_cast<float>(i + 1) / kN) * Terrain::kSize;
         float xc = (wx0 + wx1) * 0.5f;

         float h = terrain.heightAt(xc, zc);
         float pathDist = std::fabs(xc - Terrain::trailCenterX(zc))
                        + 0.6f * std::sin(zc * 0.19f + 0.3f) * std::sin(xc * 0.15f);
         float trail = smoothstepf(4.4f, 1.1f, pathDist);
         float n = 0.5f + 0.5f * std::sin(xc * 0.085f + 0.8f) * std::cos(zc * 0.070f - 0.4f);
         Vec3 grass = lerp(Vec3{0.150f, 0.255f, 0.155f}, Vec3{0.275f, 0.385f, 0.205f}, n);
         Vec3 col = lerp(grass, Vec3{0.430f, 0.305f, 0.180f}, trail * 0.94f);

         // Podmokle obnizenia / oczka wodne.
         float wet = smoothstepf(-0.25f, -1.9f, h);
         col = lerp(col, Vec3{0.115f, 0.265f, 0.300f}, wet * 0.86f);
         // Wzgorza.
         col = lerp(col, Vec3{0.390f, 0.420f, 0.290f}, smoothstepf(3.6f, 6.2f, h) * 0.62f);
         // Cieniowanie reliefu.
         float hx = terrain.heightAt(xc + 2.0f, zc) - terrain.heightAt(xc - 2.0f, zc);
         float shade = clampf(1.0f + hx * 0.16f, 0.80f, 1.16f);
         col = col * shade;

         // Wyrazne strefy bagienne: glebokie bloto (braz) i kaluze (turkus).
         for (int zi = 0; zi < zoneCount; ++zi) {
            const SwampZone &z = zones[zi];
            float dx = (xc - Terrain::trailCenterX(z.z)) / z.rx;
            float dz = (zc - z.z) / z.rz;
            float r = std::sqrt(dx * dx + dz * dz);
            float k = 1.0f - smoothstepf(0.45f, 1.0f, r);
            if (k <= 0.0f) continue;
            float mudMix = k * z.mud * (1.0f - z.water * 0.35f);
            col = lerp(col, Vec3{0.300f, 0.185f, 0.095f}, clampf(mudMix * 0.72f, 0.0f, 0.82f));
            if (z.water > 0.30f) {
               float waterMix = k * smoothstepf(0.30f, 0.70f, z.water);
               col = lerp(col, Vec3{0.075f, 0.270f, 0.355f}, clampf(waterMix * 0.88f, 0.0f, 0.90f));
            }
         }

         // Rzeka pod mostem.
         float riverDz = std::fabs(zc - Terrain::kRiverZ);
         float riverDx = std::fabs(xc - Terrain::trailCenterX(Terrain::kRiverZ));
         float river = (1.0f - smoothstepf(5.0f, 12.0f, riverDz))
                     * (1.0f - smoothstepf(20.0f, 31.0f, riverDx));
         col = lerp(col, Vec3{0.065f, 0.255f, 0.360f}, river * 0.94f);

         UiColor c{clampf(col.x, 0.0f, 1.0f), clampf(col.y, 0.0f, 1.0f), clampf(col.z, 0.0f, 1.0f), 1.0f};
         ui.addRect(kMapX + static_cast<float>(i) * cell, kMapY + static_cast<float>(j) * cell,
                    kMapX + static_cast<float>(i + 1) * cell + 0.25f,
                    kMapY + static_cast<float>(j + 1) * cell + 0.25f, c);
      }
   }

   // Trasa Start -> Baza (przerywana linia po srodku traktu).
   const int kRouteSamples = 26;
   float prevX = 0.0f, prevY = 0.0f;
   for (int s = 0; s <= kRouteSamples; ++s) {
      float t = static_cast<float>(s) / static_cast<float>(kRouteSamples);
      float wz = lerpf(Terrain::kSpawnZ, Terrain::kBaseZ, t);
      float wx = Terrain::trailCenterX(wz);
      float sx = 0.0f, sy = 0.0f;
      worldToMap(wx, wz, sx, sy);
      if (s > 0) {
         ui.addDashedLine(prevX, prevY, sx, sy, 1.4f, 5.0f, 4.0f, uiAlpha(kUiCream, 0.30f));
      }
      prevX = sx;
      prevY = sy;
   }

   // Mostek na rzece.
   float bxx0 = 0.0f, byy0 = 0.0f, bxx1 = 0.0f, byy1 = 0.0f;
   worldToMap(Terrain::trailCenterX(Terrain::kRiverZ) - 2.6f, -123.0f, bxx0, byy0);
   worldToMap(Terrain::trailCenterX(Terrain::kRiverZ) + 2.6f, -101.0f, bxx1, byy1);
   ui.addRect(std::min(bxx0, bxx1), std::min(byy0, byy1),
              std::max(bxx0, bxx1), std::max(byy0, byy1), UiColor{0.67f, 0.48f, 0.25f, 1.0f});
   ui.addFrame(std::min(bxx0, bxx1) - 1.0f, std::min(byy0, byy1) - 1.0f,
               std::max(bxx0, bxx1) + 1.0f, std::max(byy0, byy1) + 1.0f, 1.0f, kUiDark);

   // Delikatna siatka co 64 m.
   for (int g = 0; g <= 4; ++g) {
      float p = kMapX + (static_cast<float>(g) / 4.0f) * kMapSize;
      float q = kMapY + (static_cast<float>(g) / 4.0f) * kMapSize;
      ui.addRect(p - 0.5f, kMapY, p + 0.5f, kMapY + kMapSize, uiAlpha(kUiCream, 0.10f));
      ui.addRect(kMapX, q - 0.5f, kMapX + kMapSize, q + 0.5f, uiAlpha(kUiCream, 0.10f));
   }
}

void DrcUi::update(const InputState &input, float dt, const Terrain &terrain)
{
   actions_ = UiActions{};
   activeTarget_ = TouchTarget::None;
   touchOnMap_ = false;

   const bool touchDown = input.touch && !prevTouch_;
   if (input.touch) {
      lastTouchX_ = input.touchX;
      lastTouchY_ = input.touchY;
      float wx = 0.0f, wz = 0.0f;
      if (kDriveHit.contains(input.touchX, input.touchY)) {
         activeTarget_ = TouchTarget::Drive;
         if (touchDown) actions_.toggleFourWD = true;
      } else if (kDiffHit.contains(input.touchX, input.touchY)) {
         activeTarget_ = TouchTarget::DiffLock;
         if (touchDown) actions_.toggleDiffLock = true;
      } else if (kWinchReelHit.contains(input.touchX, input.touchY)) {
         activeTarget_ = TouchTarget::WinchReel;
         actions_.winchReel = true;
      } else if (kWinchLooseHit.contains(input.touchX, input.touchY)) {
         activeTarget_ = TouchTarget::WinchLoose;
         actions_.winchLoose = true;
      } else if (screenToMap(input.touchX, input.touchY, wx, wz)) {
         activeTarget_ = TouchTarget::Map;
         touchOnMap_ = true;
         markerWorld_.x = wx;
         markerWorld_.z = wz;
         markerPulse_ = 1.0f;
      } else {
         activeTarget_ = TouchTarget::Other;
      }
   }

   prevTouch_ = input.touch;
   markerWorld_.y = terrain.heightAt(markerWorld_.x, markerWorld_.z);
   markerPulse_ = std::max(0.0f, markerPulse_ - dt * 1.8f);
}

void DrcUi::build(const InputState &input, const Vehicle &vehicle,
                  const UiTelemetry &telemetry, std::vector<UIVertex> &out) const
{
   out.clear();
   UiDraw ui(out, kDrcWidth, kDrcHeight, kMaxVertices, kDrcWidth, kDrcHeight);

   // --- Tlo i panele ------------------------------------------------------
   ui.addRect(0.0f, 0.0f, 854.0f, 480.0f, kUiBg);

   // Naglowek.
   ui.addRect(0.0f, 0.0f, 854.0f, 50.0f, kUiPanelLight);
   ui.addRect(0.0f, 49.0f, 854.0f, 51.0f, kUiAccent);
   ui.addText("SWAMPU", 18.0f, 10.0f, 3, kUiCream);
   ui.addRect(174.0f, 14.0f, 176.0f, 37.0f, uiAlpha(kUiAccent, 0.8f));
   ui.addText("MAPA BAGIEN", 190.0f, 15.0f, 2, kUiAccent);
   char timeBuf[32];
   formatTime(telemetry.missionTime, timeBuf, sizeof(timeBuf));
   char timeLine[48];
   std::snprintf(timeLine, sizeof(timeLine), "CZAS %s", timeBuf);
   ui.addText(timeLine, 836.0f, 17.0f, 2, telemetry.deliveryReady ? kUiGreen : kUiCream,
              UiDraw::AlignRight);

   // Panele: lewy, mapa, prawy.
   ui.addRect(12.0f, 58.0f, 210.0f, 434.0f, kUiPanel);
   ui.addFrame(12.0f, 58.0f, 210.0f, 434.0f, 1.0f, kUiBorder);
   ui.addRect(222.0f, 58.0f, 626.0f, 434.0f, kUiPanel);
   ui.addFrame(222.0f, 58.0f, 626.0f, 434.0f, 1.0f, kUiBorder);
   ui.addRect(638.0f, 58.0f, 842.0f, 434.0f, kUiPanel);
   ui.addFrame(638.0f, 58.0f, 842.0f, 434.0f, 1.0f, kUiBorder);

   // --- Lewa kolumna: przyciski dotykowe ----------------------------------
   ui.addText("STEROWANIE", 111.0f, 66.0f, 2, kUiCream, UiDraw::AlignCenter);
   ui.addRect(22.0f, 94.0f, 200.0f, 95.0f, kUiBorder);

   // NAPED (4x4 / 2WD).
   {
      const bool active = activeTarget_ == TouchTarget::Drive;
      ui.addRect(kDriveHit.x0, kDriveHit.y0, kDriveHit.x1, kDriveHit.y1,
                 active ? uiAlpha(kUiAccent, 0.24f) : kUiPanelLight);
      ui.addFrame(kDriveHit.x0, kDriveHit.y0, kDriveHit.x1, kDriveHit.y1, 2.0f,
                  active ? kUiAccent : kUiBorder);
      ui.addText("NAPĘD", 111.0f, 114.0f, 2, kUiCream, UiDraw::AlignCenter);
      ui.addText(vehicle.fourWD() ? "4X4" : "2WD", 111.0f, 138.0f, 3,
                 vehicle.fourWD() ? kUiGreen : kUiOrange, UiDraw::AlignCenter);
      ui.addText("DOTKNIJ: ZMIEŃ", 111.0f, 178.0f, 1, kUiMuted, UiDraw::AlignCenter);
   }

   // BLOKADA DYF.
   {
      const bool active = activeTarget_ == TouchTarget::DiffLock;
      ui.addRect(kDiffHit.x0, kDiffHit.y0, kDiffHit.x1, kDiffHit.y1,
                 active ? uiAlpha(kUiAccent, 0.24f) : kUiPanelLight);
      ui.addFrame(kDiffHit.x0, kDiffHit.y0, kDiffHit.x1, kDiffHit.y1, 2.0f,
                  active ? kUiAccent : kUiBorder);
      ui.addText("BLOKADA DYF.", 111.0f, 214.0f, 1, kUiAccent, UiDraw::AlignCenter);
      ui.addText(vehicle.diffLock() ? "TAK" : "NIE", 111.0f, 229.0f, 3,
                 vehicle.diffLock() ? kUiGreen : kUiMuted, UiDraw::AlignCenter);
      ui.addText("DOTKNIJ: ZMIEŃ", 111.0f, 267.0f, 1, kUiMuted, UiDraw::AlignCenter);
   }

   // WYCIAGARKA (Zwijaj / Luzuj).
   {
      ui.addRect(22.0f, 292.0f, 200.0f, 428.0f, kUiPanelLight);
      ui.addFrame(22.0f, 292.0f, 200.0f, 428.0f, 1.0f, kUiBorder);
      ui.addText("WYCIĄGARKA", 111.0f, 299.0f, 1, kUiAccent, UiDraw::AlignCenter);
      char line[48];
      if (telemetry.winchAttached) {
         std::snprintf(line, sizeof(line), "LINA: %04.1fM %04.0fN",
                       static_cast<double>(telemetry.winchLength),
                       static_cast<double>(telemetry.winchTension));
      } else {
         std::snprintf(line, sizeof(line), "LINA: LUZNA");
      }
      ui.addText(line, 111.0f, 315.0f, 1, telemetry.winchAttached ? kUiOrange : kUiMuted,
                 UiDraw::AlignCenter);
      // Pasek napiecia liny.
      const float tensionT = clampf(telemetry.winchTension / 11000.0f, 0.0f, 1.0f);
      ui.addRect(32.0f, 334.0f, 190.0f, 342.0f, kUiDark);
      if (tensionT > 0.01f) {
         ui.addRect(32.0f, 334.0f, 32.0f + 158.0f * tensionT, 342.0f,
                    tensionT > 0.75f ? kUiRed : kUiAccent);
      }
      ui.addFrame(32.0f, 334.0f, 190.0f, 342.0f, 1.0f, kUiBorder);

      const bool reelActive = activeTarget_ == TouchTarget::WinchReel;
      ui.addRect(kWinchReelHit.x0, kWinchReelHit.y0, kWinchReelHit.x1, kWinchReelHit.y1,
                 reelActive ? uiAlpha(kUiAccent, 0.30f) : kUiPanel);
      ui.addFrame(kWinchReelHit.x0, kWinchReelHit.y0, kWinchReelHit.x1, kWinchReelHit.y1, 2.0f,
                  reelActive ? kUiAccent : kUiBorder);
      ui.addText("ZWIJAJ", 111.0f, 360.0f, 2, kUiCream, UiDraw::AlignCenter);

      const bool looseActive = activeTarget_ == TouchTarget::WinchLoose;
      ui.addRect(kWinchLooseHit.x0, kWinchLooseHit.y0, kWinchLooseHit.x1, kWinchLooseHit.y1,
                 looseActive ? uiAlpha(kUiAccent, 0.30f) : kUiPanel);
      ui.addFrame(kWinchLooseHit.x0, kWinchLooseHit.y0, kWinchLooseHit.x1, kWinchLooseHit.y1, 2.0f,
                  looseActive ? kUiAccent : kUiBorder);
      ui.addText("LUZUJ", 111.0f, 396.0f, 2, kUiCream, UiDraw::AlignCenter);
   }

   // --- Srodek: mapa ------------------------------------------------------
   ui.addText("MAPA BAGIEN 384M", 238.0f, 66.0f, 1, kUiAccent);
   ui.addText("N", kMapX + kMapSize - 8.0f, 66.0f, 1, kUiCream, UiDraw::AlignRight);
   // Warstwa mapy (cache statyczny: teren, strefy, trasa, most, siatka).
   for (const UIVertex &v : mapLayer_) {
      if (out.size() < kMaxVertices) out.push_back(v);
   }
   ui.addFrame(kMapX - 2.0f, kMapY - 2.0f, kMapX + kMapSize + 2.0f, kMapY + kMapSize + 2.0f, 2.0f, kUiBorder);

   // Start.
   float startX = 0.0f, startY = 0.0f;
   worldToMap(Terrain::kSpawnX, Terrain::kSpawnZ, startX, startY);
   ui.addDiamond(startX, startY, 7.0f, 2.0f, kUiCream);
   ui.addRect(startX - 2.0f, startY - 2.0f, startX + 2.0f, startY + 2.0f, kUiCream);
   ui.addText("START", startX + 11.0f, startY - 5.0f, 1, kUiCream);

   // Baza Północna.
   float baseX = 0.0f, baseY = 0.0f;
   worldToMap(Terrain::baseX(), Terrain::kBaseZ, baseX, baseY);
   ui.addDiamond(baseX, baseY, 9.0f, 2.5f, kUiAccent);
   ui.addRect(baseX - 3.0f, baseY - 3.0f, baseX + 3.0f, baseY + 3.0f, kUiAccent);
   if (baseX + 46.0f < kMapX + kMapSize) {
      ui.addText("BAZA", baseX + 13.0f, baseY - 5.0f, 1, kUiAccent);
   } else {
      ui.addText("BAZA", baseX - 13.0f, baseY - 5.0f, 1, kUiAccent, UiDraw::AlignRight);
   }

   // Pojazd (zywa pozycja i kierunek).
   float vx = 0.0f, vy = 0.0f;
   worldToMap(vehicle.position().x, vehicle.position().z, vx, vy);
   const float yaw = vehicle.yaw();
   const float fx = -std::sin(yaw), fy = -std::cos(yaw);
   const float rx = -fy, ry = fx;
   ui.addDiamond(vx, vy, 15.0f, 3.0f, uiAlpha(kUiAccent, 0.35f + markerPulse_ * 0.25f));
   ui.addTriangle(vx + fx * 11.0f, vy + fy * 11.0f,
                  vx - fx * 7.0f + rx * 7.0f, vy - fy * 7.0f + ry * 7.0f,
                  vx - fx * 7.0f - rx * 7.0f, vy - fy * 7.0f - ry * 7.0f, kUiDark);
   ui.addTriangle(vx + fx * 9.0f, vy + fy * 9.0f,
                  vx - fx * 6.0f + rx * 5.5f, vy - fy * 6.0f + ry * 5.5f,
                  vx - fx * 6.0f - rx * 5.5f, vy - fy * 6.0f - ry * 5.5f, kUiCream);
   ui.addTriangle(vx + fx * 4.0f, vy + fy * 4.0f,
                  vx - fx * 2.0f + rx * 2.2f, vy - fy * 2.0f + ry * 2.2f,
                  vx - fx * 2.0f - rx * 2.2f, vy - fy * 2.0f - ry * 2.2f, kUiAccent);

   // Znacznik dotykowy + linia przerywana od pojazdu.
   float mx = 0.0f, my = 0.0f;
   worldToMap(markerWorld_.x, markerWorld_.z, mx, my);
   ui.addDashedLine(vx, vy, mx, my, 1.5f, 6.0f, 5.0f, uiAlpha(kUiOrange, 0.55f));
   const float pulse = 7.0f + markerPulse_ * 9.0f;
   ui.addDiamond(mx, my, pulse, 2.5f, uiAlpha(kUiOrange, 0.45f + markerPulse_ * 0.5f));
   ui.addDiamond(mx, my, 7.0f, 2.5f, kUiOrange);
   ui.addRect(mx - 2.0f, my - 2.0f, mx + 2.0f, my + 2.0f, kUiOrange);

   // --- Prawa kolumna: ladunek i diagnostyka ------------------------------
   ui.addText("ŁADUNEK", 648.0f, 68.0f, 2, kUiCream);
   ui.addRect(648.0f, 94.0f, 832.0f, 95.0f, kUiBorder);

   const VehiclePhysics &phys = vehicle.physics();
   struct CargoRow
   {
      const char *name;
      int have;
      int total;
      UiColor color;
   };
   const CargoRow cargo[3] = {
      {"Drewno", phys.cargoLogs(), 4, kUiAccent},
      {"Skrzynki", phys.cargoCrates(), 2, kUiOrange},
      {"Narzędzia", phys.cargoToolbox(), 1, kUiGreen},
   };
   char line[64];
   for (int i = 0; i < 3; ++i) {
      const float y = 102.0f + static_cast<float>(i) * 18.0f;
      ui.addText(cargo[i].name, 648.0f, y, 1, kUiCream);
      const float barX0 = 718.0f, barX1 = 786.0f;
      ui.addRect(barX0, y + 2.0f, barX1, y + 8.0f, kUiDark);
      const float frac = cargo[i].total > 0
         ? clampf(static_cast<float>(cargo[i].have) / static_cast<float>(cargo[i].total), 0.0f, 1.0f)
         : 0.0f;
      if (frac > 0.01f) {
         ui.addRect(barX0, y + 2.0f, barX0 + (barX1 - barX0) * frac, y + 8.0f, cargo[i].color);
      }
      ui.addFrame(barX0, y + 2.0f, barX1, y + 8.0f, 1.0f, kUiBorder);
      std::snprintf(line, sizeof(line), "%d/%d", cargo[i].have, cargo[i].total);
      ui.addText(line, 832.0f, y, 1, cargo[i].color, UiDraw::AlignRight);
   }

   ui.addRect(648.0f, 158.0f, 832.0f, 159.0f, uiAlpha(kUiBorder, 0.75f));
   ui.addText("DIAGNOSTYKA", 648.0f, 166.0f, 1, kUiAccent);

   const float speedKmh = std::fabs(vehicle.speed()) * 3.6f;
   const float rpm = vehicle.rpm();
   const float heading = std::fmod(-yaw * 180.0f / kPi + 720.0f, 360.0f);
   const float yDiag = 182.0f;
   std::snprintf(line, sizeof(line), "PRĘDKOŚĆ: %04.1f KM/H", static_cast<double>(speedKmh));
   ui.addText(line, 648.0f, yDiag, 1, kUiGreen);
   std::snprintf(line, sizeof(line), "OBROTY: %04.0f RPM", static_cast<double>(rpm));
   ui.addText(line, 648.0f, yDiag + 15.0f, 1, rpm > 4300.0f ? kUiRed : kUiAccent);
   std::snprintf(line, sizeof(line), "NAPĘD: %s", vehicle.fourWD() ? "4X4" : "2WD");
   ui.addText(line, 648.0f, yDiag + 30.0f, 1, vehicle.fourWD() ? kUiGreen : kUiOrange);
   std::snprintf(line, sizeof(line), "BLOKADA: %s", vehicle.diffLock() ? "TAK" : "NIE");
   ui.addText(line, 648.0f, yDiag + 45.0f, 1, vehicle.diffLock() ? kUiGreen : kUiMuted);
   std::snprintf(line, sizeof(line), "REDUKTOR: %s", vehicle.lowRange() ? "1-L" : "BRAK");
   ui.addText(line, 648.0f, yDiag + 60.0f, 1, vehicle.lowRange() ? kUiGreen : kUiMuted);
   if (telemetry.winchAttached) {
      std::snprintf(line, sizeof(line), "LINA: %04.1fM %04.0fN",
                    static_cast<double>(telemetry.winchLength),
                    static_cast<double>(telemetry.winchTension));
   } else {
      std::snprintf(line, sizeof(line), "LINA: LUZNA");
   }
   ui.addText(line, 648.0f, yDiag + 75.0f, 1, telemetry.winchAttached ? kUiOrange : kUiMuted);
   std::snprintf(line, sizeof(line), "UŚLIZG: %04.2f", static_cast<double>(vehicle.slip()));
   ui.addText(line, 648.0f, yDiag + 90.0f, 1, vehicle.slip() > 0.30f ? kUiOrange : kUiCream);
   std::snprintf(line, sizeof(line), "WODA: %04.2f M", static_cast<double>(vehicle.water()));
   ui.addText(line, 648.0f, yDiag + 105.0f, 1, vehicle.water() > 0.10f ? kUiAccent : kUiMuted);
   std::snprintf(line, sizeof(line), "MASA: %04.0f KG", static_cast<double>(vehicle.physics().mass()));
   ui.addText(line, 648.0f, yDiag + 120.0f, 1, kUiCream);

   ui.addRect(648.0f, 328.0f, 832.0f, 329.0f, uiAlpha(kUiBorder, 0.75f));
   std::snprintf(line, sizeof(line), "KURS: %s (%03.0f)", compass8(heading),
                 static_cast<double>(heading));
   ui.addText(line, 648.0f, 336.0f, 1, kUiCream);
   std::snprintf(line, sizeof(line), "FPS: %02.0f (CEL 30)", static_cast<double>(telemetry.fps));
   ui.addText(line, 648.0f, 351.0f, 1, kUiCream);
   ui.addText(input.connected ? "VPAD: OK" : "VPAD: BRAK", 648.0f, 366.0f, 1,
              input.connected ? kUiGreen : kUiRed);
   ui.addText("TV HUD: AKTYWNY", 648.0f, 381.0f, 1, kUiGreen);
   if (telemetry.deliveryReady) {
      ui.addText("DOSTAWA: GOTOWA", 648.0f, 396.0f, 1, kUiGreen);
   } else if (telemetry.inBaseZone) {
      ui.addText("DOSTAWA: ZATRZYMAJ SIĘ", 648.0f, 396.0f, 1, kUiOrange);
   } else {
      ui.addText("DOSTAWA: DO BAZY", 648.0f, 396.0f, 1, kUiMuted);
   }
   std::snprintf(line, sizeof(line), "KAMERA: %+04.0f DEG", static_cast<double>(telemetry.cameraYawDeg));
   ui.addText(line, 648.0f, 411.0f, 1, kUiMuted);

   // --- Stopka ------------------------------------------------------------
   ui.addRect(0.0f, 442.0f, 854.0f, 480.0f, kUiPanelLight);
   ui.addRect(0.0f, 442.0f, 854.0f, 443.0f, uiAlpha(kUiBorder, 0.9f));
   if (telemetry.deliveryReady) {
      ui.addText("DOSTAWA GOTOWA - ZATRZYMAJ POJAZD W BAZIE", 16.0f, 455.0f, 1, kUiGreen);
   } else if (telemetry.inBaseZone) {
      ui.addText("JESTEŚ W STREFIE BAZY - ZATRZYMAJ POJAZD", 16.0f, 455.0f, 1, kUiOrange);
   } else {
      ui.addText("DOTKNIJ MAPY = ZNACZNIK | LEWA KOLUMNA = STEROWANIE", 16.0f, 455.0f, 1, kUiCream);
   }
   ui.addText("SWAMPU // ETAP 5", 838.0f, 455.0f, 1, kUiAccent, UiDraw::AlignRight);

   // --- Kursor dotyku (na wierzchu) --------------------------------------
   if (input.touch) {
      const bool onButton = activeTarget_ == TouchTarget::Drive || activeTarget_ == TouchTarget::DiffLock ||
                            activeTarget_ == TouchTarget::WinchReel || activeTarget_ == TouchTarget::WinchLoose;
      const UiColor cursorCol = onButton ? kUiAccent : (touchOnMap_ ? kUiCream : kUiRed);
      const float r = 13.0f + markerPulse_ * 5.0f;
      ui.addCorners(input.touchX, input.touchY, r, 2.5f, cursorCol);
      ui.addRect(input.touchX - 1.5f, input.touchY - 1.5f, input.touchX + 1.5f, input.touchY + 1.5f,
                 cursorCol);
   }
}

} // namespace swampu
