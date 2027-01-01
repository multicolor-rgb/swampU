#include "mission.hpp"

#include <algorithm>
#include <cmath>

namespace swampu
{

bool MissionState::cargoComplete(const Vehicle &vehicle)
{
   const VehiclePhysics &p = vehicle.physics();
   return p.cargoLogs() >= kRequiredLogs
       && p.cargoCrates() >= kRequiredCrates
       && p.cargoToolbox() >= kRequiredToolbox;
}

float MissionState::distanceToBase(const Vehicle &vehicle, const Level &level)
{
   const Vec3 base = level.basePoint();
   const Vec3 pos = vehicle.position();
   const float dx = base.x - pos.x;
   const float dz = base.z - pos.z;
   return std::sqrt(dx * dx + dz * dz);
}

bool MissionState::inBaseZone(const Vehicle &vehicle, const Level &level)
{
   return distanceToBase(vehicle, level) <= kDeliveryRadius;
}

bool MissionState::slowEnough(const Vehicle &vehicle)
{
   return std::fabs(vehicle.speed()) <= kDeliveryMaxSpeed;
}

bool MissionState::deliveryReady(const Vehicle &vehicle, const Level &level)
{
   return cargoComplete(vehicle) && inBaseZone(vehicle, level) && slowEnough(vehicle);
}

MissionEvent MissionState::update(float dt, bool confirmPressed, const Vehicle &vehicle,
                                  const Level &level)
{
   if (dt < 0.0f || !std::isfinite(dt)) dt = 0.0f;

   switch (phase) {
   case GamePhase::Title:
      if (confirmPressed) {
         phase = GamePhase::Playing;
         elapsed = 0.0f;
         completionTime = 0.0f;
         return MissionEvent::Start;
      }
      return MissionEvent::None;

   case GamePhase::Playing:
      elapsed += dt;
      if (deliveryReady(vehicle, level)) {
         phase = GamePhase::Complete;
         completionTime = elapsed;
         return MissionEvent::Complete;
      }
      return MissionEvent::None;

   case GamePhase::Complete:
      if (confirmPressed) {
         phase = GamePhase::Playing;
         elapsed = 0.0f;
         completionTime = 0.0f;
         return MissionEvent::Restart;
      }
      return MissionEvent::None;
   }
   return MissionEvent::None;
}

} // namespace swampu
