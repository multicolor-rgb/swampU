#include "app.hpp"

#include <algorithm>
#include <cmath>

#include <vpad/input.h>
#include <whb/gfx.h>

namespace swampu
{

bool App::init(std::string &error)
{
   error.clear();

   terrain_.buildMesh(meshes_.meshes[MeshTerrain]);
   level_.buildProps(meshes_.meshes[MeshProps]);
   level_.buildBridge(meshes_.meshes[MeshBridge]);
   level_.buildWater(meshes_.meshes[MeshWater]);
   meshes_.meshes[MeshBody] = Vehicle::buildBodyMesh();
   meshes_.meshes[MeshCargo] = Vehicle::buildCargoMesh();
   meshes_.meshes[MeshWheel] = Vehicle::buildWheelMesh();
   meshes_.meshes[MeshBeam] = Vehicle::buildBeamMesh();

   if (!renderer_.init(meshes_, error)) {
      return false;
   }

   // Audio jest opcjonalne: brak urzadzenia nie blokuje startu gry.
   audio_.init();

   mudMap_.clear();
   vehicle_.reset(level_, &mudMap_);
   winch_.reset();
   camYawOffset_ = 0.0f;
   camElevation_ = 0.36f;
   camManualTimer_ = 0.0f;
   cameraInitialized_ = false;
   titleCamAngle_ = 0.65f;
   prevTouch_ = false;
   time_ = 0.0f;
   fps_ = 30.0f;
   mission_ = MissionState{};
   drawCalls_.reserve(16);
   uiVertices_.reserve(DrcUi::kMaxVertices);
   tvUiVertices_.reserve(TvHud::kMaxVertices);

   // Title Screen: ubłocona terenowka stoi na starcie, kamera krazy wokol niej.
   stampTitleMud(vehicle_);
   updateTitleCamera(0.0f, level_, vehicle_, true);

   initialized_ = true;
   return true;
}

void App::shutdown()
{
   if (initialized_) {
      audio_.shutdown();
      renderer_.shutdown();
      initialized_ = false;
   }
}

void App::stampTitleMud(const Vehicle &vehicle)
{
   const Vec3 p = vehicle.position();
   // Blotna plama i slady kol wokol pojazdu (tylko wyglad Title Screenu).
   mudMap_.stamp(p.x, p.z, 2.6f, 0.55f);
   mudMap_.stamp(p.x - 0.95f, p.z - 1.32f, 1.15f, 0.85f);
   mudMap_.stamp(p.x + 0.95f, p.z - 1.32f, 1.15f, 0.85f);
   mudMap_.stamp(p.x - 0.95f, p.z + 1.42f, 1.15f, 0.85f);
   mudMap_.stamp(p.x + 0.95f, p.z + 1.42f, 1.15f, 0.85f);
   mudMap_.stamp(p.x + 1.6f, p.z + 2.6f, 1.8f, 0.45f);
   mudMap_.stamp(p.x - 1.4f, p.z - 3.4f, 1.6f, 0.40f);
}

void App::resetWorld()
{
   mudMap_.clear();
   vehicle_.reset(level_, &mudMap_);
   winch_.reset();
   ropeMesh_.vertices.clear();
   ropeMesh_.indices.clear();
   camYawOffset_ = 0.0f;
   camElevation_ = 0.36f;
   camManualTimer_ = 0.0f;
   cameraInitialized_ = false;
   updateCamera(0.0f, level_, vehicle_, true);
}

void App::resetVehicleOnly()
{
   vehicle_.reset(level_, &mudMap_);
   winch_.reset();
   ropeMesh_.vertices.clear();
   ropeMesh_.indices.clear();
   camYawOffset_ = 0.0f;
   camManualTimer_ = 0.0f;
   updateCamera(0.0f, level_, vehicle_, true);
}

void App::updateCameraInput(float dt, const InputState &input)
{
   bool manual = std::fabs(input.rightX) > 0.01f || std::fabs(input.rightY) > 0.01f;
   if (manual) {
      camYawOffset_ = clampf(camYawOffset_ + input.rightX * 1.9f * dt, -2.55f, 2.55f);
      camElevation_ = clampf(camElevation_ + input.rightY * 1.1f * dt, 0.10f, 1.05f);
      camManualTimer_ = 1.1f;
   } else {
      camManualTimer_ = std::max(0.0f, camManualTimer_ - dt);
      if (camManualTimer_ <= 0.0f) {
         camYawOffset_ *= std::exp(-1.7f * dt);
         if (std::fabs(camYawOffset_) < 0.002f) camYawOffset_ = 0.0f;
      }
   }
}

void App::updateCamera(float dt, const Level &level, const Vehicle &vehicle, bool snap)
{
   float yaw = vehicle.yaw() + camYawOffset_;
   Vec3 orbitForward{-std::sin(yaw), 0.0f, -std::cos(yaw)};
   Vec3 back = -orbitForward;

   Vec3 vpos = vehicle.position();
   Vec3 vf = vehicle.forward();
   Vec3 target = vpos + Vec3{0.0f, 0.70f, 0.0f} + vf * 0.60f;

   float horizontal = camDistance_ * std::cos(camElevation_);
   float vertical = camDistance_ * std::sin(camElevation_);
   Vec3 desired = target + back * horizontal + Vec3{0.0f, vertical, 0.0f};

   float ground = level.surfaceAt(desired.x, desired.z).height + 1.15f;
   if (desired.y < ground) desired.y = ground;

   if (snap || !cameraInitialized_) {
      camPos_ = desired;
      camTarget_ = target;
      cameraInitialized_ = true;
      return;
   }

   float posK = 1.0f - std::exp(-7.5f * dt);
   float targetK = 1.0f - std::exp(-11.0f * dt);
   camPos_ = lerp(camPos_, desired, posK);
   camTarget_ = lerp(camTarget_, target, targetK);

   float minY = level.surfaceAt(camPos_.x, camPos_.z).height + 1.05f;
   if (camPos_.y < minY) camPos_.y = minY;
}

void App::updateTitleCamera(float dt, const Level &level, const Vehicle &vehicle, bool snap)
{
   if (snap) {
      titleCamAngle_ = 0.65f;
   } else {
      titleCamAngle_ += dt * 0.16f;
      if (titleCamAngle_ > 2.0f * kPi) titleCamAngle_ -= 2.0f * kPi;
   }

   const Vec3 vpos = vehicle.position();
   const Vec3 target = vpos + Vec3{0.0f, 0.78f, 0.0f};
   const float radius = 7.8f;
   const float elev = 0.24f + 0.02f * std::sin(titleCamAngle_ * 0.7f);
   const float horiz = radius * std::cos(elev);
   const float vert = radius * std::sin(elev);
   Vec3 desired{target.x + std::cos(titleCamAngle_) * horiz,
                target.y + vert,
                target.z + std::sin(titleCamAngle_) * horiz};

   const float ground = level.surfaceAt(desired.x, desired.z).height + 0.90f;
   if (desired.y < ground) desired.y = ground;

   if (snap) {
      camPos_ = desired;
      camTarget_ = target;
      return;
   }

   const float k = 1.0f - std::exp(-6.0f * dt);
   camPos_ = lerp(camPos_, desired, k);
   camTarget_ = lerp(camTarget_, target, k);
}

void App::updateIdleAudio(float dt)
{
   AudioParams idle{};
   idle.rpm = 900.0f;
   idle.throttle = 0.0f;
   idle.slip = 0.0f;
   idle.mud = 0.0f;
   idle.water = 0.0f;
   idle.speed = 0.0f;
   idle.winchAttached = false;
   idle.winchTension = 0.0f;
   idle.winchReel = false;
   idle.winchLoose = false;
   idle.masterVolume = 0.85f;
   AudioEvents events{};
   audio_.update(idle, events, dt);
}

void App::buildDrawCalls(const CameraView &camera, bool title)
{
   (void)camera;
   drawCalls_.clear();
   auto add = [&](MeshSlot slot, const Mat4 &model, const Vec4 &material, const Vec4 &tint) {
      DrawCall c{};
      c.slot = slot;
      c.model = model;
      c.tint = tint;
      c.material = material;
      drawCalls_.push_back(c);
   };
   const Vec4 white{1.0f, 1.0f, 1.0f, 1.0f};
   add(MeshTerrain, Mat4::identity(), Vec4{0.42f, 22.0f, 1.0f, 0.30f}, white);
   add(MeshProps, Mat4::identity(), Vec4{0.22f, 18.0f, 0.0f, 0.22f}, white);
   add(MeshBridge, Mat4::identity(), Vec4{0.30f, 26.0f, 0.0f, 0.38f}, white);
   add(MeshWater, Mat4::identity(), Vec4{1.10f, 86.0f, 0.15f, 1.0f}, white);

   const Mat4 bodyModel = vehicle_.modelMatrix();
   if (title) {
      // Title Screen: ciemniejszy, mokry i ubłocony lakier oraz koła.
      const Vec4 muddyBody{0.78f, 0.64f, 0.50f, 1.0f};
      const Vec4 muddyCargo{0.80f, 0.66f, 0.52f, 1.0f};
      const Vec4 muddyWheel{0.72f, 0.57f, 0.44f, 1.0f};
      add(MeshBody, bodyModel, Vec4{0.82f, 38.0f, 0.0f, 0.94f}, muddyBody);
      add(MeshCargo, bodyModel, Vec4{0.40f, 24.0f, 0.0f, 0.72f}, muddyCargo);
      for (int i = 0; i < VehiclePhysics::kWheelCount; ++i) {
         add(MeshWheel, vehicle_.wheelModelMatrix(i), Vec4{0.42f, 30.0f, 0.0f, 0.86f},
             muddyWheel);
      }
   } else {
      add(MeshBody, bodyModel, Vec4{0.56f, 42.0f, 0.0f, 0.72f}, white);
      add(MeshCargo, bodyModel, Vec4{0.34f, 22.0f, 0.0f, 0.48f}, white);
      for (int i = 0; i < VehiclePhysics::kWheelCount; ++i) {
         add(MeshWheel, vehicle_.wheelModelMatrix(i), Vec4{0.48f, 34.0f, 0.0f, 0.58f}, white);
      }
   }
   // Reflektory swieca zawsze (rowniez na Title Screenie).
   add(MeshBeam, bodyModel, Vec4{0.0f, 0.0f, 0.0f, 1.0f}, white);
}

void App::frame(float dt, const InputState &input)
{
   if (!initialized_) return;
   dt = clampf(dt, 0.0f, 0.1f);
   time_ += dt;

   if (dt > 1.0e-4f) {
      fps_ = clampf(lerpf(fps_, 1.0f / dt, 0.08f), 1.0f, 120.0f);
   }

   // Potwierdzenie: A lub swieze dotkniecie GamePada (krawedz).
   const bool touchEdge = input.touch && !prevTouch_;
   const bool confirm = input.pressed(VPAD_BUTTON_A) || touchEdge;
   const MissionEvent event = mission_.update(dt, confirm, vehicle_, level_);
   prevTouch_ = input.touch;

   if (event == MissionEvent::Start || event == MissionEvent::Restart) {
      resetWorld();
      ui_.primeTouch(input.touch);
   } else if (event == MissionEvent::Complete) {
      winch_.reset();
      vehicle_.clearExternalForce();
      ropeMesh_.vertices.clear();
      ropeMesh_.indices.clear();
   }

   const GamePhase phase = mission_.phase;
   UiTelemetry telemetry{};

   if (phase == GamePhase::Playing) {
      // W grze A nadal resetuje tylko pojazd i wyciagarke (bez resetu czasu misji).
      if (event == MissionEvent::None && input.pressed(VPAD_BUTTON_A)) {
         resetVehicleOnly();
      }

      updateCameraInput(dt, input);

      const bool prevFourWD = vehicle_.fourWD();
      const bool prevDiffLock = vehicle_.diffLock();
      const bool prevLowRange = vehicle_.lowRange();

      // Dotyk GamePada: przyciski generuja akcje na te same settery co klawisze.
      ui_.update(input, dt, terrain_);
      const UiActions actions = ui_.actions();
      if (actions.toggleFourWD) vehicle_.toggleFourWD();
      if (actions.toggleDiffLock) vehicle_.toggleDiffLock();

      // Wyciagarka liczy sile dla biezacej pozycji; fizyka ja aplikuje.
      winch_.update(dt, input, vehicle_, level_, actions.winchReel, actions.winchLoose);
      vehicle_.setExternalForce(winch_.force(), winch_.forcePoint());
      vehicle_.update(dt, input, level_, &mudMap_);
      if (!winch_.attached()) vehicle_.clearExternalForce();
      ropeMesh_ = winch_.buildRopeMesh(vehicle_);

      // Zdarzenia audio obejmuja zarowno klawisze X/Y/R, jak i przyciski dotykowe.
      AudioEvents audioEvents{};
      audioEvents.toggleFourWD = vehicle_.fourWD() != prevFourWD;
      audioEvents.toggleDiffLock = vehicle_.diffLock() != prevDiffLock;
      audioEvents.toggleLowRange = vehicle_.lowRange() != prevLowRange;

      float wheelMud = 0.0f;
      for (int i = 0; i < VehiclePhysics::kWheelCount; ++i) {
         wheelMud += vehicle_.physics().wheel(i).mud;
      }
      wheelMud /= static_cast<float>(VehiclePhysics::kWheelCount);

      AudioParams audioParams{};
      audioParams.rpm = vehicle_.rpm();
      audioParams.throttle = input.leftY;
      audioParams.slip = vehicle_.slip();
      audioParams.mud = clampf(wheelMud, 0.0f, 1.0f);
      audioParams.water = vehicle_.water();
      audioParams.speed = vehicle_.speed();
      audioParams.winchAttached = winch_.attached();
      audioParams.winchTension = winch_.tension();
      audioParams.winchReel = input.held(VPAD_BUTTON_ZR) || actions.winchReel;
      audioParams.winchLoose = input.held(VPAD_BUTTON_ZL) || actions.winchLoose;
      audioParams.masterVolume = 0.85f;
      audio_.update(audioParams, audioEvents, dt);

      updateCamera(dt, level_, vehicle_, false);

      telemetry.fps = fps_;
      telemetry.cameraYawDeg = camYawOffset_ * 180.0f / kPi;
      telemetry.winchAttached = winch_.attached();
      telemetry.winchLength = winch_.ropeLength();
      telemetry.winchTension = winch_.tension();
      telemetry.missionTime = mission_.elapsed;
      telemetry.inBaseZone = MissionState::inBaseZone(vehicle_, level_);
      telemetry.deliveryReady = MissionState::deliveryReady(vehicle_, level_);
      ui_.build(input, vehicle_, telemetry, uiVertices_);

      const float distanceToBase = MissionState::distanceToBase(vehicle_, level_);
      tvHud_.build(vehicle_, telemetry, distanceToBase, tvUiVertices_);
   } else {
      // Title Screen albo ekran ukonczenia misji: bez sterowania i fizyki.
      if (phase == GamePhase::Title) {
         updateTitleCamera(dt, level_, vehicle_, false);
         overlay_.buildTitleTV(time_, tvUiVertices_);
         overlay_.buildTitleDRC(time_, uiVertices_);
      } else {
         overlay_.buildCompleteTV(mission_.completionTime, vehicle_, time_, tvUiVertices_);
         overlay_.buildCompleteDRC(mission_.completionTime, vehicle_, time_, uiVertices_);
      }
      updateIdleAudio(dt);
   }

   const float aspect = static_cast<float>(renderer_.tvWidth()) / static_cast<float>(renderer_.tvHeight());
   const float fovY = radians(58.0f);
   CameraView camera{};
   camera.view = lookAt(camPos_, camTarget_, Vec3{0.0f, 1.0f, 0.0f});
   camera.projection = perspective(fovY, aspect, 0.12f, 420.0f);
   camera.viewProjection = camera.projection * camera.view;
   camera.eye = camPos_;
   camera.forward = normalize(camTarget_ - camPos_);
   camera.right = normalize(cross(camera.forward, Vec3{0.0f, 1.0f, 0.0f}));
   camera.up = cross(camera.right, camera.forward);
   camera.tanHalfFovY = std::tan(fovY * 0.5f);
   camera.tanHalfFovX = camera.tanHalfFovY * aspect;
   camera.aspect = aspect;
   camera.time = time_;

   const bool title = (phase == GamePhase::Title);
   buildDrawCalls(camera, title);

   SceneFrame scene{};
   scene.camera = camera;
   scene.mudMap = &mudMap_;
   scene.calls = drawCalls_;
   scene.rope = &ropeMesh_;
   scene.dusk = title;

   WHBGfxBeginRender();
   renderer_.renderTV(scene, &tvUiVertices_);
   renderer_.renderDRC(uiVertices_);
   WHBGfxFinishRender();

   mudMap_.clearDirty();
}

} // namespace swampu
