#pragma once
// ============================================================================
//  SwampU — aplikacja: teren, poziom, mudmapa, fizyka 4 kol, wyciagarka,
//  proceduralne audio, kamera, UI DRC i renderer TV/DRC.
// ============================================================================
#include <string>
#include <vector>

#include "audio.hpp"
#include "drc_ui.hpp"
#include "input.hpp"
#include "level.hpp"
#include "mission.hpp"
#include "mudmap.hpp"
#include "overlay_ui.hpp"
#include "renderer.hpp"
#include "terrain.hpp"
#include "tv_hud.hpp"
#include "vehicle.hpp"
#include "vertex.hpp"
#include "winch.hpp"

namespace swampu
{

class App
{
public:
   App() : level_(terrain_), ui_(terrain_) {}

   bool init(std::string &error);
   void frame(float dt, const InputState &input);
   void shutdown();

private:
   void updateCameraInput(float dt, const InputState &input);
   void updateCamera(float dt, const Level &level, const Vehicle &vehicle, bool snap);
   void updateTitleCamera(float dt, const Level &level, const Vehicle &vehicle, bool snap);
   void resetWorld();
   void resetVehicleOnly();
   void stampTitleMud(const Vehicle &vehicle);
   void updateIdleAudio(float dt);
   void buildDrawCalls(const CameraView &camera, bool title);

   Terrain terrain_;
   Level level_;
   MudMap mudMap_;
   Vehicle vehicle_;
   Winch winch_;
   DrcUi ui_;
   TvHud tvHud_;
   OverlayUi overlay_;
   MissionState mission_;
   AudioEngine audio_;
   Renderer renderer_;

   RenderMeshSet meshes_;
   Mesh3D ropeMesh_;
   std::vector<DrawCall> drawCalls_;
   std::vector<UIVertex> uiVertices_;
   std::vector<UIVertex> tvUiVertices_;

   Vec3 camPos_{0.0f, 4.0f, 30.0f};
   Vec3 camTarget_{0.0f, 1.8f, 16.0f};
   float camYawOffset_ = 0.0f;
   float camElevation_ = 0.36f;
   float camDistance_ = 8.2f;
   float camManualTimer_ = 0.0f;
   bool cameraInitialized_ = false;
   float titleCamAngle_ = 0.65f;
   bool prevTouch_ = false;

   float time_ = 0.0f;
   float fps_ = 30.0f;
   bool initialized_ = false;
};

} // namespace swampu
