#include "winch.hpp"

#include <cmath>

#include <vpad/input.h>

#include "mesh_builder.hpp"

namespace swampu
{

void Winch::reset()
{
   attached_ = false;
   treeIndex_ = -1;
   ropeLength_ = 0.0f;
   tension_ = 0.0f;
   anchor_ = Vec3{};
   force_ = Vec3{};
   forcePoint_ = Vec3{};
}

Vec3 Winch::hook(const Vehicle &vehicle) const
{
   return transformPoint(vehicle.modelMatrix(), hookLocal_);
}

void Winch::update(float dt, const InputState &input, const Vehicle &vehicle, const Level &level,
                   bool reel, bool loose)
{
   force_ = Vec3{};
   tension_ = 0.0f;
   const auto &trees = level.trees();
   Vec3 vehiclePos = vehicle.position();
   Vec3 hookPos = hook(vehicle);
   forcePoint_ = hookPos;

   if (!attached_) {
      float bestDist = 15.0f;
      int best = -1;
      for (size_t i = 0; i < trees.size(); ++i) {
         float d = length(trees[i].anchor - vehiclePos);
         if (d < bestDist) {
            bestDist = d;
            best = static_cast<int>(i);
         }
      }
      if (best >= 0) {
         attached_ = true;
         treeIndex_ = best;
         ropeLength_ = clampf(length(trees[best].anchor - hookPos), 2.0f, 15.0f);
      }
   }

   if (attached_) {
      if (treeIndex_ < 0 || static_cast<size_t>(treeIndex_) >= trees.size()) {
         reset();
         return;
      }
      anchor_ = trees[static_cast<size_t>(treeIndex_)].anchor;

      const float reelSpeed = 2.6f;
      const float looseSpeed = 2.2f;
      if (input.held(VPAD_BUTTON_ZR) || reel) {
         ropeLength_ -= reelSpeed * dt;
      }
      if (input.held(VPAD_BUTTON_ZL) || loose) {
         ropeLength_ += looseSpeed * dt;
      }
      ropeLength_ = clampf(ropeLength_, 2.0f, 15.0f);

      Vec3 toAnchor = anchor_ - hookPos;
      float dist = length(toAnchor);
      if (dist > 19.0f || dist < 0.15f) {
         reset();
         return;
      }
      if (dist > ropeLength_) {
         float stretch = dist - ropeLength_;
         tension_ = clampf(stretch * 8500.0f, 0.0f, 11000.0f);
         force_ = (toAnchor / dist) * tension_;
      }
   }
}

Mesh3D Winch::buildRopeMesh(const Vehicle &vehicle) const
{
   Mesh3D empty{};
   if (!attached_) return empty;

   MeshBuilder mb;
   const Color ropeCol{0.47f, 0.40f, 0.27f};
   const Vec3 a = hook(vehicle);
   const Vec3 b = anchor_;
   const Vec3 dir = b - a;
   float dist = length(dir);
   if (dist < 0.05f) return empty;
   float slack = std::max(0.0f, ropeLength_ - dist);
   float sag = std::min(1.2f, slack * 0.16f);
   const int segs = 10;
   Vec3 prev{};
   for (int i = 0; i <= segs; ++i) {
      float t = static_cast<float>(i) / static_cast<float>(segs);
      Vec3 p = a + dir * t + Vec3{0.0f, -sag * 4.0f * t * (1.0f - t), 0.0f};
      if (i > 0) {
         Vec3 d = normalize(p - prev);
         Vec3 side1 = normalize(cross(d, Vec3{0.0f, 1.0f, 0.0f}));
         if (lengthSq(side1) < 0.01f) side1 = Vec3{1.0f, 0.0f, 0.0f};
         Vec3 side2 = normalize(cross(d, side1));
         const float w = 0.028f;
         mb.addQuad(prev - side1 * w, prev + side1 * w, p + side1 * w, p - side1 * w, ropeCol);
         mb.addQuad(prev + side1 * w, prev - side1 * w, p - side1 * w, p + side1 * w, ropeCol);
         mb.addQuad(prev - side2 * w, prev + side2 * w, p + side2 * w, p - side2 * w, ropeCol);
         mb.addQuad(prev + side2 * w, prev - side2 * w, p - side2 * w, p + side2 * w, ropeCol);
      }
      prev = p;
   }
   return mb.take();
}

} // namespace swampu
