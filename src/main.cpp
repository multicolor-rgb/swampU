// ============================================================================
//  SwampU — punkt wejscia (Wii U / Aroma). ETAP 1: szkielet + dual-screen 3D.
// ============================================================================
#include <string>

#include <coreinit/debug.h>
#include <coreinit/time.h>
#include <gx2/swap.h>
#include <whb/gfx.h>
#include <whb/proc.h>

#include "app.hpp"
#include "input.hpp"

int main(int argc, char **argv)
{
   (void)argc;
   (void)argv;

   WHBProcInit();
   if (!WHBGfxInit()) {
      WHBProcShutdown();
      OSFatal("SwampU: WHBGfxInit() nie powiodlo sie");
   }

   // Docelowo 30 FPS (co druga synchronizacja pionowa).
   GX2SetSwapInterval(2);

   swampu::App app;
   std::string error;
   if (!app.init(error)) {
      WHBGfxShutdown();
      WHBProcShutdown();
      OSFatal(error.empty() ? "SwampU: blad inicjalizacji" : error.c_str());
   }

   swampu::Input input;
   double last = static_cast<double>(OSGetTime()) / static_cast<double>(OSTimerClockSpeed);
   while (WHBProcIsRunning()) {
      double now = static_cast<double>(OSGetTime()) / static_cast<double>(OSTimerClockSpeed);
      float dt = static_cast<float>(now - last);
      last = now;
      if (dt < 0.0f) dt = 0.0f;
      if (dt > 0.1f) dt = 0.1f;

      input.update();
      app.frame(dt, input.state());
   }

   app.shutdown();
   WHBGfxShutdown();
   WHBProcShutdown();
   return 0;
}
