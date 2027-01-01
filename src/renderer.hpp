#pragma once
// ============================================================================
//  SwampU — renderer GX2 (wut + WHB): TV 3D (niebo, teren, poziom, pojazd,
//  lina, reflektory) oraz GamePad DRC 2D (UI). Shadery: prekompilowane .gsh.
// ============================================================================
#include <cstdint>
#include <string>
#include <vector>

#include <gx2/sampler.h>
#include <gx2/texture.h>
#include <gx2r/buffer.h>
#include <whb/gfx.h>

#include "math.hpp"
#include "mudmap.hpp"
#include "vertex.hpp"

namespace swampu
{

struct CameraView
{
   Mat4 view;
   Mat4 projection;
   Mat4 viewProjection;
   Vec3 eye;
   Vec3 forward;
   Vec3 right;
   Vec3 up;
   float tanHalfFovX = 0.56f;
   float tanHalfFovY = 0.56f;
   float aspect = 16.0f / 9.0f;
   float time = 0.0f;
};

enum MeshSlot : int
{
   MeshTerrain = 0,
   MeshProps,
   MeshBridge,
   MeshWater,
   MeshBody,
   MeshCargo,
   MeshWheel,
   MeshBeam,
   MeshSlotCount
};

struct RenderMeshSet
{
   Mesh3D meshes[MeshSlotCount];
};

struct DrawCall
{
   MeshSlot slot = MeshTerrain;
   Mat4 model{};
   Vec4 tint{1.0f, 1.0f, 1.0f, 1.0f};
   Vec4 material{0.5f, 24.0f, 0.0f, 0.4f};
};

struct SceneFrame
{
   CameraView camera{};
   const MudMap *mudMap = nullptr;
   std::vector<DrawCall> calls;
   const Mesh3D *rope = nullptr;
   Vec3 beamTint{1.0f, 0.88f, 0.62f};
   bool dusk = false; // paleta zmierzchu dla Title Screenu (bez zmian shaderow)
};

class Renderer
{
public:
   Renderer() = default;
   Renderer(const Renderer &) = delete;
   Renderer &operator=(const Renderer &) = delete;

   bool init(const RenderMeshSet &meshes, std::string &error);
   void shutdown();

   void renderTV(const SceneFrame &frame) { renderTV(frame, nullptr); }
   void renderTV(const SceneFrame &frame, const std::vector<UIVertex> *tvUiVertices);
   void renderDRC(const std::vector<UIVertex> &uiVertices);

   int tvWidth() const { return tvWidth_; }
   int tvHeight() const { return tvHeight_; }
   int drcWidth() const { return drcWidth_; }
   int drcHeight() const { return drcHeight_; }

private:
   bool uploadMesh(GX2RBuffer &vbo, GX2RBuffer &ibo, const Mesh3D &mesh, uint32_t &indexCount);
   bool initMudTexture();
   void updateMudTexture(const MudMap &mudMap);
   void destroyMudTexture();
   void drawSceneCall(const DrawCall &call);
   void drawUiVertices(const std::vector<UIVertex> &uiVertices);

   WHBGfxShaderGroup sceneGroup_{};
   WHBGfxShaderGroup skyGroup_{};
   WHBGfxShaderGroup uiGroup_{};
   WHBGfxShaderGroup beamGroup_{};

   GX2RBuffer meshVbo_[MeshSlotCount]{};
   GX2RBuffer meshIbo_[MeshSlotCount]{};
   uint32_t meshIndexCount_[MeshSlotCount]{};

   GX2RBuffer skyVbo_{};
   GX2RBuffer uiVbo_{};
   GX2RBuffer ropeVbo_{};
   GX2RBuffer ropeIbo_{};
   uint32_t ropeIndexCount_ = 0;

   GX2Texture mudTexture_{};
   GX2Sampler mudSampler_{};
   bool mudTextureReady_ = false;

   uint32_t uiCapacity_ = 64000;
   int tvWidth_ = 1280;
   int tvHeight_ = 720;
   int drcWidth_ = 854;
   int drcHeight_ = 480;
   bool initialized_ = false;
};

} // namespace swampu
