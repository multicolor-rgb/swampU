#include "input.hpp"

#include <cmath>

#include <vpad/input.h>

#include "math.hpp"

namespace swampu
{
namespace
{
float applyDeadzone(float v, float deadzone)
{
   float a = std::fabs(v);
   if (a <= deadzone) return 0.0f;
   float scaled = (a - deadzone) / (1.0f - deadzone);
   return (v < 0.0f ? -scaled : scaled);
}

void clearState(InputState &s)
{
   s.leftX = s.leftY = s.rightX = s.rightY = 0.0f;
   s.hold = s.trigger = 0;
   s.touch = false;
}
} // namespace

void Input::update()
{
   VPADStatus status{};
   VPADReadError error = VPAD_READ_SUCCESS;
   int32_t read = VPADRead(VPAD_CHAN_0, &status, 1, &error);

   // Brak nowej probki: zostaw stan przyciskow/galki, ale skasuj krawedz trigger.
   if (read <= 0) {
      state_.trigger = 0;
      if (error != VPAD_READ_SUCCESS && error != VPAD_READ_NO_SAMPLES) {
         clearState(state_);
         state_.connected = false;
      }
      return;
   }

   InputState next{};
   next.connected = true;
   next.hold = status.hold;
   next.trigger = status.trigger;
   next.leftX = applyDeadzone(clampf(status.leftStick.x, -1.0f, 1.0f), 0.16f);
   next.leftY = applyDeadzone(clampf(status.leftStick.y, -1.0f, 1.0f), 0.16f);
   next.rightX = applyDeadzone(clampf(status.rightStick.x, -1.0f, 1.0f), 0.18f);
   next.rightY = applyDeadzone(clampf(status.rightStick.y, -1.0f, 1.0f), 0.18f);

   VPADTouchData raw = status.tpNormal;
   VPADTouchData calibrated{};
   VPADGetTPCalibratedPointEx(VPAD_CHAN_0, VPAD_TP_854X480, &calibrated, &raw);
   next.touch = calibrated.touched != 0;
   next.touchX = clampf(static_cast<float>(calibrated.x), 0.0f, 853.0f);
   next.touchY = clampf(static_cast<float>(calibrated.y), 0.0f, 479.0f);

   state_ = next;
}

} // namespace swampu
