#pragma once
// ============================================================================
//  SwampU — wyciagarka: najblizsze drzewo do 15 m, lina 3D, ZR zwija,
//  ZL luzuje, sila holujaca przekazywana do fizyki pojazdu.
// ============================================================================
#include "input.hpp"
#include "level.hpp"
#include "math.hpp"
#include "vehicle.hpp"
#include "vertex.hpp"

namespace swampu
{

class Winch
{
public:
   void reset();
   // reel/loose to dodatkowe sterowanie dotykowe z DRC (OR z ZR/ZL).
   void update(float dt, const InputState &input, const Vehicle &vehicle, const Level &level,
               bool reel = false, bool loose = false);

   bool attached() const { return attached_; }
   int treeIndex() const { return treeIndex_; }
   float ropeLength() const { return ropeLength_; }
   float tension() const { return tension_; }
   Vec3 anchor() const { return anchor_; }
   Vec3 hook(const Vehicle &vehicle) const;
   Vec3 force() const { return force_; }
   Vec3 forcePoint() const { return forcePoint_; }
   Mesh3D buildRopeMesh(const Vehicle &vehicle) const;

private:
   bool attached_ = false;
   int treeIndex_ = -1;
   float ropeLength_ = 0.0f;
   float tension_ = 0.0f;
   Vec3 anchor_{};
   Vec3 force_{};
   Vec3 forcePoint_{};
   Vec3 hookLocal_{0.0f, 0.05f, -1.98f}; // hak przed zderzakiem (uklad CG)
};

} // namespace swampu
