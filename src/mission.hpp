#pragma once
// ============================================================================
//  SwampU — logika petli misji: Title -> Playing -> Complete -> Playing.
//  Modul niezalezny od WUT (do testow hostowych). Nie zmienia fizyki pojazdu.
// ============================================================================
#include "level.hpp"
#include "vehicle.hpp"

namespace swampu
{

enum class GamePhase
{
   Title = 0,
   Playing,
   Complete
};

enum class MissionEvent
{
   None = 0,
   Start,    // Title -> Playing (nowa misja)
   Complete, // Playing -> Complete (ladunek dowieziony do Bazy Polnocnej)
   Restart   // Complete -> Playing (restart po A / dotyku)
};

struct MissionState
{
   static constexpr float kDeliveryRadius = 8.5f;    // m od Level::basePoint()
   static constexpr float kDeliveryMaxSpeed = 1.5f;  // m/s (~5.4 km/h)
   static constexpr int kRequiredLogs = 4;
   static constexpr int kRequiredCrates = 2;
   static constexpr int kRequiredToolbox = 1;

   GamePhase phase = GamePhase::Title;
   float elapsed = 0.0f;
   float completionTime = 0.0f;

   // Jedno wywolanie na klatke. confirmPressed to A lub swieze dotkniecie DRC.
   MissionEvent update(float dt, bool confirmPressed, const Vehicle &vehicle, const Level &level);

   static bool cargoComplete(const Vehicle &vehicle);
   static float distanceToBase(const Vehicle &vehicle, const Level &level);
   static bool inBaseZone(const Vehicle &vehicle, const Level &level);
   static bool slowEnough(const Vehicle &vehicle);
   static bool deliveryReady(const Vehicle &vehicle, const Level &level);
};

} // namespace swampu
