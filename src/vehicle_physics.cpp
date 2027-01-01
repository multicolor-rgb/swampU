#include "vehicle_physics.hpp"

#include <algorithm>

namespace swampu
{
namespace
{

Vec3 rotateLocal(const Vec3 &axisX, const Vec3 &axisY, const Vec3 &axisZ, const Vec3 &local)
{
   return axisX * local.x + axisY * local.y + axisZ * local.z;
}

Vec3 horizontalForward(const Vec3 &axisZ)
{
   Vec3 f{-axisZ.x, 0.0f, -axisZ.z};
   float len = length(f);
   if (len < 1.0e-4f) return Vec3{0.0f, 0.0f, -1.0f};
   return f / len;
}

} // namespace

VehiclePhysics::VehiclePhysics()
{
   const float xs[4] = {-0.95f, 0.95f, -0.95f, 0.95f};
   const float zs[4] = {-1.32f, -1.32f, 1.42f, 1.42f};
   for (int i = 0; i < kWheelCount; ++i) {
      wheels_[i].front = (i < 2);
      wheels_[i].hardpointLocal = Vec3{xs[i], 0.0f, zs[i]};
      wheels_[i].compression = 0.15f;
   }
   rebuildMass();
}

void VehiclePhysics::rebuildMass()
{
   mass_ = 1500.0f + static_cast<float>(logs_) * 230.0f
         + static_cast<float>(crates_) * 65.0f
         + static_cast<float>(toolbox_) * 25.0f;
   invMass_ = 1.0f / mass_;
   float load = clampf((mass_ - 1500.0f) / 1100.0f, 0.0f, 1.5f);
   // lokalne osie: X=prawo (pitch), Y=gora (yaw), Z=tyl (roll)
   float ixx = mass_ * (1.62f + 0.15f * load);
   float iyy = mass_ * (1.92f + 0.06f * load);
   float izz = mass_ * (0.58f + 0.14f * load);
   invInertiaLocal_ = Vec3{1.0f / ixx, 1.0f / iyy, 1.0f / izz};
}

void VehiclePhysics::setCargo(int logs, int crates, int toolbox)
{
   logs_ = std::max(0, logs);
   crates_ = std::max(0, crates);
   toolbox_ = std::max(0, toolbox);
   rebuildMass();
}

void VehiclePhysics::reset(const Level &level, const MudMap *mudMap)
{
   Vec3 sp = level.startPoint();
   float startY = sp.y;
   if (mudMap) startY -= std::max(0.0f, mudMap->sample(sp.x, sp.z)) * 0.24f;
   pos_ = Vec3{sp.x, startY + kRestLength + kWheelRadius - 0.15f, sp.z};
   vel_ = Vec3{0.0f, 0.0f, 0.0f};
   omega_ = Vec3{0.0f, 0.0f, 0.0f};
   axisX_ = Vec3{1.0f, 0.0f, 0.0f};
   axisY_ = Vec3{0.0f, 1.0f, 0.0f};
   axisZ_ = Vec3{0.0f, 0.0f, 1.0f};
   steer_ = 0.0f;
   accumulator_ = 0.0f;
   rpm_ = 900.0f;
   slipAvg_ = 0.0f;
   waterAvg_ = 0.0f;
   hasExternalForce_ = false;
   externalForce_ = Vec3{};
   externalPoint_ = Vec3{};
   for (int i = 0; i < kWheelCount; ++i) {
      wheels_[i].contact = true;
      wheels_[i].compression = 0.15f;
      wheels_[i].prevCompression = 0.15f;
      wheels_[i].normalForce = mass_ * 9.81f * 0.25f;
      wheels_[i].steer = 0.0f;
      wheels_[i].spin = 0.0f;
      wheels_[i].spinRate = 0.0f;
      wheels_[i].slip = 0.0f;
      wheels_[i].mud = 0.0f;
      wheels_[i].water = 0.0f;
   }
}

void VehiclePhysics::setExternalForce(const Vec3 &force, const Vec3 &worldPoint)
{
   externalForce_ = force;
   externalPoint_ = worldPoint;
   hasExternalForce_ = lengthSq(force) > 1.0e-8f;
}

void VehiclePhysics::clearExternalForce()
{
   externalForce_ = Vec3{};
   hasExternalForce_ = false;
}

Vec3 VehiclePhysics::forward() const
{
   return horizontalForward(axisZ_);
}

Vec3 VehiclePhysics::right() const
{
   float y = yaw();
   return Vec3{std::cos(y), 0.0f, -std::sin(y)};
}

float VehiclePhysics::yaw() const
{
   Vec3 f = forward();
   return std::atan2(-f.x, -f.z);
}

float VehiclePhysics::speed() const
{
   return dot(vel_, forward());
}

Vec3 VehiclePhysics::inverseInertiaWorld(const Vec3 &torque) const
{
   float lx = dot(torque, axisX_) * invInertiaLocal_.x;
   float ly = dot(torque, axisY_) * invInertiaLocal_.y;
   float lz = dot(torque, axisZ_) * invInertiaLocal_.z;
   return axisX_ * lx + axisY_ * ly + axisZ_ * lz;
}

Mat4 VehiclePhysics::modelMatrix() const
{
   return Mat4::fromBasis(axisX_, axisY_, axisZ_, pos_);
}

Mat4 VehiclePhysics::wheelModelMatrix(int index) const
{
   const WheelState &w = wheels_[index];
   Vec3 localCenter = w.hardpointLocal + Vec3{0.0f, -(kRestLength - clampf(w.compression, -kMaxDroop, kMaxCompression)), 0.0f};
   Mat4 local = Mat4::translation(localCenter) * Mat4::rotationY(-w.steer) * Mat4::rotationX(w.spin);
   return modelMatrix() * local;
}

void VehiclePhysics::step(float dt, float throttle, float steerInput, const Level &level, MudMap *mudMap)
{
   dt = clampf(dt, 0.0f, 0.1f);
   accumulator_ += dt;
   int guard = 0;
   while (accumulator_ >= kFixedStep && guard < 24) {
      stepFixed(kFixedStep, throttle, steerInput, level, mudMap);
      accumulator_ -= kFixedStep;
      ++guard;
   }
   if (guard >= 24) accumulator_ = 0.0f;
}

void VehiclePhysics::stepFixed(float dt, float throttle, float steerInput, const Level &level, MudMap *mudMap)
{
   const float maxSteer = lerpf(0.52f, 0.27f, clampf(std::fabs(speed()) / 15.0f, 0.0f, 1.0f));
   float steerTarget = clampf(steerInput, -1.0f, 1.0f) * maxSteer;
   steer_ += (steerTarget - steer_) * (1.0f - std::exp(-10.0f * dt));

   Vec3 force{0.0f, -mass_ * 9.81f, 0.0f};
   Vec3 torque{0.0f, 0.0f, 0.0f};
   if (hasExternalForce_) {
      force += externalForce_;
      torque += cross(externalPoint_ - pos_, externalForce_);
   }

   // --- Pass 1: zawieszenie / raycast -------------------------------------
   for (int i = 0; i < kWheelCount; ++i) {
      WheelState &w = wheels_[i];
      w.front = (i < 2);
      if (w.front) w.steer = steer_;
      else w.steer = 0.0f;

      Vec3 hpWorld = pos_ + rotateLocal(axisX_, axisY_, axisZ_, w.hardpointLocal);
      SurfaceInfo surface = level.surfaceAt(hpWorld.x, hpWorld.z);
      float mapMud = mudMap ? mudMap->sample(hpWorld.x, hpWorld.z) : 0.0f;
      w.mud = clampf(std::max(surface.mud, mapMud), 0.0f, 1.0f);
      w.water = clampf(surface.water, 0.0f, 1.0f);
      w.mu = clampf(0.95f - w.mud * 0.62f - w.water * 0.05f, 0.18f, 0.95f);

      float sink = surface.bridge ? 0.0f : w.mud * 0.24f;
      float groundY = surface.height - sink;
      float dist = hpWorld.y - groundY;
      float comp = kRestLength + kWheelRadius - dist;
      float prevComp = w.prevCompression;
      if (comp < -kMaxDroop) {
         comp = -kMaxDroop;
         w.contact = false;
         w.normalForce = 0.0f;
      } else {
         w.contact = true;
         float compVel = clampf((comp - prevComp) / dt, -4.0f, 4.0f);
         float spring = kSpringRate * comp + kDamperRate * compVel;
         if (comp <= 0.0f || spring < 0.0f) spring = 0.0f;
         if (spring > 60000.0f) spring = 60000.0f;
         w.normalForce = spring;
         w.contactNormal = surface.normal;
         w.contactPoint = Vec3{hpWorld.x, groundY, hpWorld.z};
         if (spring > 0.0f) {
            Vec3 nf = surface.normal * spring;
            force += nf;
            torque += cross(w.contactPoint - pos_, nf);
         }
      }
      w.compression = comp;
      w.prevCompression = comp;
   }

   // --- Pass 2: naped, opony, opory ---------------------------------------
   Vec3 worldF = forward();
   Vec3 worldR = normalize(cross(worldF, Vec3{0.0f, 1.0f, 0.0f}));
   float vFwd = dot(vel_, worldF);

   float driveTotal = 0.0f;
   float brakeTotal = 0.0f;
   if (throttle > 0.02f) {
      driveTotal = throttle * 10500.0f;
      if (drive_.lowRange) {
         driveTotal *= 1.45f;
         if (vFwd > 6.8f) driveTotal *= clampf((8.2f - vFwd) / 1.4f, 0.0f, 1.0f);
      } else if (vFwd > 13.8f) {
         driveTotal *= clampf((15.2f - vFwd) / 1.4f, 0.0f, 1.0f);
      }
   } else if (throttle < -0.02f) {
      if (vFwd > 0.5f) {
         brakeTotal = -throttle * 18000.0f;
      } else {
         driveTotal = throttle * (drive_.lowRange ? 9500.0f : 6800.0f);
         if (vFwd < -5.5f) driveTotal = 0.0f;
      }
   }

   float cap[kWheelCount]{};
   for (int i = 0; i < kWheelCount; ++i) {
      cap[i] = (wheels_[i].contact && wheels_[i].normalForce > 1.0f)
             ? wheels_[i].mu * wheels_[i].normalForce : 0.0f;
   }

   float driveF[kWheelCount]{};
   float requestedF[kWheelCount]{};
   bool driven[kWheelCount]{};
   int driveCount = 0;
   for (int i = 0; i < kWheelCount; ++i) {
      driven[i] = drive_.fourWD || i >= 2;
      if (driven[i]) ++driveCount;
      wheels_[i].slip = 0.0f;
   }

   if (std::fabs(driveTotal) > 1.0f && driveCount > 0) {
      float share = driveTotal / static_cast<float>(driveCount);
      if (drive_.diffLock) {
         int axleStart = drive_.fourWD ? 0 : 2;
         float totalCap = 0.0f;
         for (int i = axleStart; i < axleStart + (drive_.fourWD ? 4 : 2); ++i) totalCap += cap[i];
         float count = static_cast<float>(drive_.fourWD ? 4 : 2);
         float actualTotal = clampf(share * count, -totalCap, totalCap);
         float per = actualTotal / count;
         for (int i = 0; i < kWheelCount; ++i) {
            if (!driven[i]) continue;
            driveF[i] = per;
            requestedF[i] = share;
            float reqAbs = std::fabs(share);
            if (reqAbs > 1.0f) wheels_[i].slip = clampf((reqAbs - std::fabs(per)) / reqAbs, 0.0f, 1.0f);
         }
      } else {
         for (int axle = 0; axle < 2; ++axle) {
            int l = axle * 2;
            int r = l + 1;
            float axleTorque = 0.0f;
            if (drive_.fourWD) axleTorque = driveTotal * 0.5f;
            else if (axle == 1) axleTorque = driveTotal;
            if (!driven[l]) continue;
            float halfTorque = axleTorque * 0.5f;
            float axleCap = std::min(cap[l], cap[r]); // otwarty dyfer: slabsze kolo ogranicza os
            float per = clampf(halfTorque, -axleCap, axleCap);
            driveF[l] = per;
            driveF[r] = per;
            requestedF[l] = requestedF[r] = halfTorque;
            float reqAbs = std::fabs(halfTorque);
            if (reqAbs > 1.0f) {
               float slip = clampf((reqAbs - std::fabs(per)) / reqAbs, 0.0f, 1.0f);
               wheels_[l].slip = slip;
               wheels_[r].slip = slip;
            }
         }
      }
   }

   float slipSum = 0.0f;
   float waterSum = 0.0f;
   for (int i = 0; i < kWheelCount; ++i) {
      WheelState &w = wheels_[i];
      waterSum += w.water;
      if (!w.contact || w.normalForce <= 1.0f) {
         w.spinRate = driven[i] ? -clampf(throttle, -1.0f, 1.0f) * 22.0f : 0.0f;
         w.spin += w.spinRate * dt;
         continue;
      }

      float cs = std::cos(w.steer);
      float sn = std::sin(w.steer);
      Vec3 wf = normalize(worldF * cs + worldR * sn);
      Vec3 wr = normalize(cross(wf, Vec3{0.0f, 1.0f, 0.0f}));
      Vec3 rel = w.contactPoint - pos_;
      Vec3 velC = vel_ + cross(omega_, rel);
      float vLong = dot(velC, wf);
      float vLat = dot(velC, wr);

      float longForce = 0.0f;
      if (std::fabs(driveTotal) > 1.0f && driven[i]) {
         longForce += driveF[i];
      }
      if (brakeTotal > 0.01f && std::fabs(vLong) > 0.15f) {
         float bf = clampf(brakeTotal * 0.25f, 0.0f, cap[i] * 0.95f);
         longForce += -((vLong >= 0.0f) ? bf : -bf);
      } else if (std::fabs(throttle) < 0.02f && std::fabs(vLong) > 0.2f) {
         float eb = std::min(0.035f * w.normalForce, cap[i] * 0.25f);
         longForce += -((vLong >= 0.0f) ? eb : -eb);
      }

      float latStiff = mass_ * (3.9f - w.mud * 1.9f) * 0.25f;
      float latForce = -vLat * latStiff;
      float latCap = cap[i] * (0.92f - w.water * 0.12f);
      latForce = clampf(latForce, -latCap, latCap);

      float rollCoef = 0.035f + w.mud * 0.26f + w.water * 0.14f;
      Vec3 vh{velC.x, 0.0f, velC.z};
      float vhLen = length(vh);
      Vec3 rollForce{};
      if (vhLen > 0.04f) {
         rollForce = -(vh / vhLen) * (rollCoef * w.normalForce);
      }

      Vec3 tireF = wf * longForce + wr * latForce + rollForce;
      force += tireF;
      torque += cross(rel, tireF);

      float driveSign = (driveTotal >= 0.0f) ? 1.0f : -1.0f;
      float spinRate = -vLong / kWheelRadius;
      if (driven[i] && w.slip > 0.001f) {
         spinRate -= driveSign * w.slip * 20.0f;
      }
      w.spinRate = clampf(spinRate, -60.0f, 60.0f);
      w.spin += w.spinRate * dt;
      slipSum += w.slip;

      if (mudMap && w.mud > 0.02f) {
         float amount = (0.35f + 2.20f * w.mud + 2.60f * w.slip) * dt;
         float radius = 0.62f + w.mud * 0.28f;
         mudMap->stampDirectional(w.contactPoint.x, w.contactPoint.z, wf.x, wf.z,
                                  0.30f, radius, amount);
      }
   }

   slipAvg_ = slipSum / static_cast<float>(kWheelCount);
   waterAvg_ = waterSum / static_cast<float>(kWheelCount);

   // Lekki opor powietrza + opor wody.
   float vLen = length(vel_);
   force += -vel_ * (0.42f * vLen);
   if (waterAvg_ > 0.05f) {
      force += -vel_ * (mass_ * waterAvg_ * 0.55f);
   }

   // --- Integracja --------------------------------------------------------
   vel_ += force * (invMass_ * dt);
   omega_ += inverseInertiaWorld(torque) * dt;
   // Tlumienie katowe (stabilnosc zawieszenia i kontaktu opon).
   omega_ *= std::exp(-1.35f * dt);
   if (lengthSq(omega_) < 1.0e-7f) omega_ = Vec3{};

   pos_ += vel_ * dt;

   axisX_ += cross(omega_, axisX_) * dt;
   axisY_ += cross(omega_, axisY_) * dt;
   axisZ_ += cross(omega_, axisZ_) * dt;
   axisZ_ = normalize(axisZ_);
   Vec3 newX = normalize(cross(axisY_, axisZ_));
   if (lengthSq(newX) < 1.0e-5f) newX = axisX_;
   axisX_ = newX;
   axisY_ = normalize(cross(axisZ_, axisX_));

   // Miekkie granice swiata.
   bool hitEdge = false;
   if (pos_.x > Terrain::kSoftLimitX) { pos_.x = Terrain::kSoftLimitX; hitEdge = true; }
   if (pos_.x < -Terrain::kSoftLimitX) { pos_.x = -Terrain::kSoftLimitX; hitEdge = true; }
   if (pos_.z > Terrain::kSoftLimitZMax) { pos_.z = Terrain::kSoftLimitZMax; hitEdge = true; }
   if (pos_.z < Terrain::kSoftLimitZMin) { pos_.z = Terrain::kSoftLimitZMin; hitEdge = true; }
   if (hitEdge) {
      vel_.x *= 0.25f;
      vel_.z *= 0.25f;
   }

   float targetRpm = 900.0f + std::fabs(vFwd) * 230.0f + slipAvg_ * 2600.0f
                   + (drive_.lowRange ? 350.0f : 0.0f);
   targetRpm = clampf(targetRpm, 850.0f, 5200.0f);
   rpm_ = lerpf(rpm_, targetRpm, clampf(8.0f * dt, 0.0f, 1.0f));
}

} // namespace swampu
