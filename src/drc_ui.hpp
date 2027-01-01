#pragma once
// ============================================================================
//  SwampU — interfejs 2D GamePada (DRC 854x480):
//  lewa kolumna = przyciski dotykowe (naped, blokada dyf., wyciagarka),
//  srodek = mapa bagien (strefy blota/wody, Start, Baza, pojazd),
//  prawa kolumna = stan ladunku i diagnostyka pojazdu.
// ============================================================================
#include <vector>

#include "input.hpp"
#include "terrain.hpp"
#include "vehicle.hpp"
#include "vertex.hpp"

namespace swampu
{

struct UiTelemetry
{
   float fps = 30.0f;
   float cameraYawDeg = 0.0f;
   bool winchAttached = false;
   float winchLength = 0.0f;
   float winchTension = 0.0f;
   float missionTime = 0.0f;
   bool inBaseZone = false;
   bool deliveryReady = false;
};

// Akcje wygenerowane przez dotykowe UI (wykonywane przez App na Vehicle/Winch).
struct UiActions
{
   bool toggleFourWD = false;
   bool toggleDiffLock = false;
   bool winchReel = false;
   bool winchLoose = false;
};

class DrcUi
{
public:
   static constexpr int kDrcWidth = 854;
   static constexpr int kDrcHeight = 480;
   static constexpr size_t kMaxVertices = 64000;

   // Plansza mapy w pikselach logicznych DRC (854x480).
   static constexpr float kMapX = 252.0f;
   static constexpr float kMapY = 84.0f;
   static constexpr float kMapSize = 340.0f;

   explicit DrcUi(const Terrain &terrain);

   // Aktualizuje dotyk, przyciski i znacznik (wywolywane raz na klatke).
   void update(const InputState &input, float dt, const Terrain &terrain);
   const UiActions &actions() const { return actions_; }

   // Synchronizuje wykrywanie krawedzi dotyku po zmianie ekranu (title/complete).
   void primeTouch(bool down) { prevTouch_ = down; activeTarget_ = TouchTarget::None; actions_ = UiActions{}; }

   // Buduje geometrie UI (nadpisuje out).
   void build(const InputState &input, const Vehicle &vehicle,
              const UiTelemetry &telemetry, std::vector<UIVertex> &out) const;

   Vec3 markerWorld() const { return markerWorld_; }
   bool touchOnMap() const { return touchOnMap_; }

   static bool screenToMap(float sx, float sy, float &worldX, float &worldZ);
   static void worldToMap(float wx, float wz, float &sx, float &sy);

private:
   enum class TouchTarget
   {
      None,
      Drive,
      DiffLock,
      WinchReel,
      WinchLoose,
      Map,
      Other
   };

   void buildMapLayer(const Terrain &terrain);

   Vec3 markerWorld_{26.0f, 0.0f, -34.0f};
   float markerPulse_ = 0.0f;
   bool touchOnMap_ = false;
   bool prevTouch_ = false;
   TouchTarget activeTarget_ = TouchTarget::None;
   UiActions actions_{};
   float lastTouchX_ = -1.0f;
   float lastTouchY_ = -1.0f;
   std::vector<UIVertex> mapLayer_;
};

} // namespace swampu
