#pragma once
// ============================================================================
//  SwampU — fizyka terenowki: sztywne nadwozie + 4 kola (raycast/spring),
//  przyczepnosc zalezna od blota, naped 4x4/2WD, blokada dyf., reduktor.
//  Modul jest niezalezny od WUT (mozna testowac na hoscie).
// ============================================================================
#include <cmath>

#include "level.hpp"
#include "math.hpp"
#include "mudmap.hpp"

namespace swampu
{

struct WheelState
{
   bool front = false;
   Vec3 hardpointLocal{};
   bool contact = false;
   float compression = 0.15f;
   float prevCompression = 0.15f;
   float normalForce = 0.0f;
   float steer = 0.0f;
   float spin = 0.0f;
   float spinRate = 0.0f;
   float slip = 0.0f;
   float mud = 0.0f;
   float water = 0.0f;
   float mu = 0.95f;
   Vec3 contactPoint{};
   Vec3 contactNormal{0.0f, 1.0f, 0.0f};
};

struct DriveState
{
   bool fourWD = true;
   bool diffLock = false;
   bool lowRange = false;
};

class VehiclePhysics
{
public:
   static constexpr int kWheelCount = 4;
   static constexpr float kRestLength = 0.42f;
   static constexpr float kWheelRadius = 0.52f;
   static constexpr float kMaxDroop = 0.18f;
   static constexpr float kMaxCompression = 0.30f;
   static constexpr float kSpringRate = 42000.0f;
   static constexpr float kDamperRate = 3600.0f;
   static constexpr float kFixedStep = 1.0f / 120.0f;

   VehiclePhysics();

   void reset(const Level &level, const MudMap *mudMap = nullptr);

   // Ustawiane przed krokiem symulacji (wyciagarka itp.).
   void setExternalForce(const Vec3 &force, const Vec3 &worldPoint);
   void clearExternalForce();

   void step(float dt, float throttle, float steer, const Level &level, MudMap *mudMap = nullptr);

   void setDriveState(const DriveState &state) { drive_ = state; }
   const DriveState &driveState() const { return drive_; }
   void setFourWD(bool v) { drive_.fourWD = v; }
   void setDiffLock(bool v) { drive_.diffLock = v; }
   void setLowRange(bool v) { drive_.lowRange = v; }

   void setCargo(int logs, int crates, int toolbox);
   int cargoLogs() const { return logs_; }
   int cargoCrates() const { return crates_; }
   int cargoToolbox() const { return toolbox_; }
   float mass() const { return mass_; }

   Vec3 position() const { return pos_; }
   Vec3 velocity() const { return vel_; }
   Vec3 forward() const;
   Vec3 right() const;
   Vec3 up() const { return axisY_; }
   float yaw() const;
   float speed() const;
   float speedKmh() const { return std::fabs(speed()) * 3.6f; }
   float engineRpm() const { return rpm_; }
   float slipAverage() const { return slipAvg_; }
   float waterDepth() const { return waterAvg_; }

   Mat4 modelMatrix() const;
   Mat4 wheelModelMatrix(int index) const;
   const WheelState &wheel(int index) const { return wheels_[index]; }

private:
   void stepFixed(float dt, float throttle, float steerInput, const Level &level, MudMap *mudMap);
   void rebuildMass();
   Vec3 inverseInertiaWorld(const Vec3 &torque) const;

   Vec3 pos_{};
   Vec3 vel_{};
   Vec3 omega_{};
   Vec3 axisX_{1.0f, 0.0f, 0.0f};
   Vec3 axisY_{0.0f, 1.0f, 0.0f};
   Vec3 axisZ_{0.0f, 0.0f, 1.0f};

   float mass_ = 1500.0f;
   float invMass_ = 1.0f / 1500.0f;
   Vec3 invInertiaLocal_{1.0f, 1.0f, 1.0f};

   DriveState drive_{};
   WheelState wheels_[kWheelCount]{};
   float steer_ = 0.0f;
   float accumulator_ = 0.0f;
   float rpm_ = 900.0f;
   float slipAvg_ = 0.0f;
   float waterAvg_ = 0.0f;

   Vec3 externalForce_{};
   Vec3 externalPoint_{};
   bool hasExternalForce_ = false;

   int logs_ = 4;
   int crates_ = 2;
   int toolbox_ = 1;
};

} // namespace swampu
