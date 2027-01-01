#pragma once
// ============================================================================
//  SwampU — terenowka: opakowanie fizyki 4 kol, sterowanie trybami napedu,
//  czesci modelu 3D (nadwozie, ladowanie, kola, reflektory).
// ============================================================================
#include "input.hpp"
#include "level.hpp"
#include "math.hpp"
#include "mudmap.hpp"
#include "vehicle_physics.hpp"
#include "vertex.hpp"

namespace swampu
{

class Vehicle
{
public:
   Vehicle() = default;

   void reset(const Level &level, const MudMap *mudMap = nullptr);
   void update(float dt, const InputState &input, const Level &level, MudMap *mudMap = nullptr);

   void setExternalForce(const Vec3 &force, const Vec3 &worldPoint) { physics_.setExternalForce(force, worldPoint); }
   void clearExternalForce() { physics_.clearExternalForce(); }

   Mat4 modelMatrix() const { return physics_.modelMatrix(); }
   Mat4 wheelModelMatrix(int index) const { return physics_.wheelModelMatrix(index); }

   Vec3 position() const { return physics_.position(); }
   float yaw() const { return physics_.yaw(); }
   float speed() const { return physics_.speed(); }
   Vec3 forward() const { return physics_.forward(); }
   Vec3 right() const { return physics_.right(); }

   const VehiclePhysics &physics() const { return physics_; }
   VehiclePhysics &physics() { return physics_; }

   const DriveState &drive() const { return physics_.driveState(); }
   bool fourWD() const { return physics_.driveState().fourWD; }
   bool diffLock() const { return physics_.driveState().diffLock; }
   bool lowRange() const { return physics_.driveState().lowRange; }
   void toggleFourWD() { physics_.setFourWD(!physics_.driveState().fourWD); }
   void toggleDiffLock() { physics_.setDiffLock(!physics_.driveState().diffLock); }
   void toggleLowRange() { physics_.setLowRange(!physics_.driveState().lowRange); }
   float rpm() const { return physics_.engineRpm(); }
   float speedKmh() const { return physics_.speedKmh(); }
   float slip() const { return physics_.slipAverage(); }
   float water() const { return physics_.waterDepth(); }
   float loadKg() const { return physics_.mass() - 1500.0f; }

   // Model w ukladzie wzgledem srodka masy (y=0 to ok. 1 m nad ziemia).
   static Mesh3D buildBodyMesh();
   static Mesh3D buildCargoMesh();
   static Mesh3D buildWheelMesh();
   static Mesh3D buildBeamMesh();

private:
   VehiclePhysics physics_{};
};

} // namespace swampu
