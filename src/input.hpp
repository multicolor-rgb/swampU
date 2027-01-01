#pragma once
// ============================================================================
//  SwampU — wejscie Wii U GamePad (VPAD): galki, przyciski, dotyk DRC.
//  Wspolrzedne dotyku sa kalibrowane do 854x480 (piksele ekranu GamePada).
// ============================================================================
#include <cstdint>

namespace swampu
{

struct InputState
{
   float leftX = 0.0f;
   float leftY = 0.0f;
   float rightX = 0.0f;
   float rightY = 0.0f;
   uint32_t hold = 0;
   uint32_t trigger = 0;

   bool touch = false;
   float touchX = 0.0f; // 0..853
   float touchY = 0.0f; // 0..479

   bool connected = false;

   bool pressed(uint32_t button) const { return (trigger & button) != 0; }
   bool held(uint32_t button) const { return (hold & button) != 0; }
};

class Input
{
public:
   void update();
   const InputState &state() const { return state_; }

private:
   InputState state_{};
};

} // namespace swampu
