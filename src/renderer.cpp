#include "renderer.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vector>

#include <gx2/draw.h>
#include <gx2/event.h>
#include <gx2/mem.h>
#include <gx2/registers.h>
#include <gx2/shaders.h>
#include <gx2r/draw.h>
#include <gx2r/resource.h>
#include <gx2r/surface.h>
#include <whb/gfx.h>

namespace swampu
{
namespace
{

constexpr GX2RResourceFlags kMudTextureFlags =
   GX2R_RESOURCE_BIND_TEXTURE | GX2R_RESOURCE_USAGE_CPU_READ |
   GX2R_RESOURCE_USAGE_CPU_WRITE | GX2R_RESOURCE_USAGE_GPU_READ;

// --- Bloki uniform (std140, zgodne z shaders/*.vert|frag) -------------------
struct alignas(16) SceneBlock
{
   Mat4 viewProj;     // 64
   Vec4 cameraPos;    // xyz, w = czas
   Vec4 sunDir;       // xyz, w = intensywnosc
   Vec4 sunColor;     // rgb
   Vec4 skyColor;     // rgb
   Vec4 groundColor;  // rgb
   Vec4 fogColor;     // rgb, w = gestosc
   Vec4 fogParams;    // x start, y gestosc, z potega, w globalna wilgoc
};
static_assert(sizeof(SceneBlock) == 176, "SceneBlock != 176 B (std140)");

struct alignas(16) ObjectBlock
{
   Mat4 model;
   Vec4 tint;
   Vec4 material; // x spec, y shininess, z detal, w wilgoc
};
static_assert(sizeof(ObjectBlock) == 96, "ObjectBlock != 96 B (std140)");

struct alignas(16) SkyBlock
{
   Vec4 camRight;
   Vec4 camUp;
   Vec4 camForward;
   Vec4 cameraPos;
   Vec4 sunDir;
   Vec4 sunColor;
   Vec4 horizonColor;
   Vec4 zenithColor;
   Vec4 fogColor;
};
static_assert(sizeof(SkyBlock) == 144, "SkyBlock != 144 B (std140)");

const Vec3 kSunDirection = normalize(Vec3{0.46f, 0.34f, 0.64f});
constexpr float kSunIntensity = 1.38f;
const Vec4 kSunColor{1.00f, 0.75f, 0.47f, 1.0f};
const Vec4 kSkyColor{0.26f, 0.38f, 0.44f, 1.0f};
const Vec4 kGroundColor{0.13f, 0.12f, 0.085f, 1.0f};
const Vec4 kFogColor{0.30f, 0.375f, 0.35f, 1.0f};
constexpr float kFogDensity = 0.0125f;
const Vec4 kFogParams{6.0f, kFogDensity, 1.35f, 0.42f};

bool readContentFile(const char *path, std::vector<uint8_t> &out, std::string &error)
{
   FILE *file = std::fopen(path, "rb");
   if (!file) {
      error = std::string("Nie moge otworzyc pliku: ") + path;
      return false;
   }
   if (std::fseek(file, 0, SEEK_END) != 0) {
      std::fclose(file);
      error = std::string("Blad fseek: ") + path;
      return false;
   }
   long size = std::ftell(file);
   std::rewind(file);
   if (size <= 0) {
      std::fclose(file);
      error = std::string("Pusty plik: ") + path;
      return false;
   }
   out.resize(static_cast<size_t>(size));
   size_t got = std::fread(out.data(), 1, out.size(), file);
   std::fclose(file);
   if (got != out.size()) {
      error = std::string("Krotki odczyt: ") + path;
      return false;
   }
   return true;
}

bool loadShaderGroup(WHBGfxShaderGroup &group, const char *path, std::string &error)
{
   std::vector<uint8_t> bytes;
   if (!readContentFile(path, bytes, error)) return false;
   if (!WHBGfxLoadGFDShaderGroup(&group, 0, bytes.data())) {
      error = std::string("WHBGfxLoadGFDShaderGroup nie wczytal: ") + path;
      return false;
   }
   return true;
}

bool createBuffer(GX2RBuffer &buffer, GX2RResourceFlags bind, uint32_t elemSize, uint32_t elemCount,
                  const void *data, size_t dataBytes)
{
   std::memset(&buffer, 0, sizeof(buffer));
   buffer.flags = bind | GX2R_RESOURCE_USAGE_CPU_READ | GX2R_RESOURCE_USAGE_CPU_WRITE | GX2R_RESOURCE_USAGE_GPU_READ;
   buffer.elemSize = elemSize;
   buffer.elemCount = elemCount;
   if (!GX2RCreateBuffer(&buffer)) {
      std::memset(&buffer, 0, sizeof(buffer));
      return false;
   }
   if (data && dataBytes > 0) {
      void *ptr = GX2RLockBufferEx(&buffer, GX2R_RESOURCE_BIND_NONE);
      if (!ptr) {
         GX2RDestroyBufferEx(&buffer, GX2R_RESOURCE_BIND_NONE);
         std::memset(&buffer, 0, sizeof(buffer));
         return false;
      }
      std::memcpy(ptr, data, dataBytes);
      GX2RUnlockBufferEx(&buffer, GX2R_RESOURCE_BIND_NONE);
   }
   return true;
}

void destroyBuffer(GX2RBuffer &buffer)
{
   if (buffer.buffer) {
      GX2RDestroyBufferEx(&buffer, GX2R_RESOURCE_BIND_NONE);
   }
   std::memset(&buffer, 0, sizeof(buffer));
}

void bindSceneAttributes(GX2RBuffer &vbo)
{
   GX2RSetAttributeBuffer(&vbo, 0, sizeof(SceneVertex), offsetof(SceneVertex, px));
   GX2RSetAttributeBuffer(&vbo, 1, sizeof(SceneVertex), offsetof(SceneVertex, nx));
   GX2RSetAttributeBuffer(&vbo, 2, sizeof(SceneVertex), offsetof(SceneVertex, r));
   GX2RSetAttributeBuffer(&vbo, 3, sizeof(SceneVertex), offsetof(SceneVertex, u));
}

void bindBeamAttributes(GX2RBuffer &vbo)
{
   GX2RSetAttributeBuffer(&vbo, 0, sizeof(SceneVertex), offsetof(SceneVertex, px));
   GX2RSetAttributeBuffer(&vbo, 1, sizeof(SceneVertex), offsetof(SceneVertex, r));
   GX2RSetAttributeBuffer(&vbo, 2, sizeof(SceneVertex), offsetof(SceneVertex, u));
}

} // namespace

bool Renderer::init(const RenderMeshSet &meshes, std::string &error)
{
   error.clear();
   if (initialized_) return true;

   GX2ColorBuffer *tv = WHBGfxGetTVColourBuffer();
   GX2ColorBuffer *drc = WHBGfxGetDRCColourBuffer();
   if (tv) { tvWidth_ = static_cast<int>(tv->surface.width); tvHeight_ = static_cast<int>(tv->surface.height); }
   if (drc) { drcWidth_ = static_cast<int>(drc->surface.width); drcHeight_ = static_cast<int>(drc->surface.height); }

   // --- Shadery -----------------------------------------------------------
   if (!loadShaderGroup(sceneGroup_, "/vol/content/shaders/scene.gsh", error)) { shutdown(); return false; }
   if (!loadShaderGroup(skyGroup_, "/vol/content/shaders/sky.gsh", error)) { shutdown(); return false; }
   if (!loadShaderGroup(uiGroup_, "/vol/content/shaders/ui.gsh", error)) { shutdown(); return false; }
   if (!loadShaderGroup(beamGroup_, "/vol/content/shaders/beam.gsh", error)) { shutdown(); return false; }

   if (!WHBGfxInitShaderAttribute(&sceneGroup_, "aPosition", 0, offsetof(SceneVertex, px), GX2_ATTRIB_FORMAT_FLOAT_32_32_32) ||
       !WHBGfxInitShaderAttribute(&sceneGroup_, "aNormal", 1, offsetof(SceneVertex, nx), GX2_ATTRIB_FORMAT_FLOAT_32_32_32) ||
       !WHBGfxInitShaderAttribute(&sceneGroup_, "aColor", 2, offsetof(SceneVertex, r), GX2_ATTRIB_FORMAT_FLOAT_32_32_32) ||
       !WHBGfxInitShaderAttribute(&sceneGroup_, "aUV", 3, offsetof(SceneVertex, u), GX2_ATTRIB_FORMAT_FLOAT_32_32)) {
      error = "Brak atrybutow w scene.gsh (aPosition/aNormal/aColor/aUV)";
      shutdown();
      return false;
   }
   WHBGfxInitFetchShader(&sceneGroup_);

   if (!WHBGfxInitShaderAttribute(&beamGroup_, "aPosition", 0, offsetof(SceneVertex, px), GX2_ATTRIB_FORMAT_FLOAT_32_32_32) ||
       !WHBGfxInitShaderAttribute(&beamGroup_, "aColor", 1, offsetof(SceneVertex, r), GX2_ATTRIB_FORMAT_FLOAT_32_32_32) ||
       !WHBGfxInitShaderAttribute(&beamGroup_, "aUV", 2, offsetof(SceneVertex, u), GX2_ATTRIB_FORMAT_FLOAT_32_32)) {
      error = "Brak atrybutow w beam.gsh (aPosition/aColor/aUV)";
      shutdown();
      return false;
   }
   WHBGfxInitFetchShader(&beamGroup_);

   if (!WHBGfxInitShaderAttribute(&skyGroup_, "aPosition", 0, 0, GX2_ATTRIB_FORMAT_FLOAT_32_32)) {
      error = "Brak atrybutu aPosition w sky.gsh";
      shutdown();
      return false;
   }
   WHBGfxInitFetchShader(&skyGroup_);

   if (!WHBGfxInitShaderAttribute(&uiGroup_, "aPosition", 0, offsetof(UIVertex, x), GX2_ATTRIB_FORMAT_FLOAT_32_32) ||
       !WHBGfxInitShaderAttribute(&uiGroup_, "aColor", 1, offsetof(UIVertex, r), GX2_ATTRIB_FORMAT_FLOAT_32_32_32_32)) {
      error = "Brak atrybutow w ui.gsh (aPosition/aColor)";
      shutdown();
      return false;
   }
   WHBGfxInitFetchShader(&uiGroup_);

   // --- Siatki ------------------------------------------------------------
   static const char *slotNames[MeshSlotCount] = {
      "terenu", "poziomu", "mostu", "wody", "nadwozia", "ladunku", "kola", "reflektorow"
   };
   for (int i = 0; i < MeshSlotCount; ++i) {
      if (!uploadMesh(meshVbo_[i], meshIbo_[i], meshes.meshes[i], meshIndexCount_[i])) {
         error = std::string("Nie udalo sie wgrac siatki: ") + slotNames[i];
         shutdown();
         return false;
      }
   }

   const float skyVertices[3][2] = {{-1.0f, -1.0f}, {3.0f, -1.0f}, {-1.0f, 3.0f}};
   if (!createBuffer(skyVbo_, GX2R_RESOURCE_BIND_VERTEX_BUFFER, sizeof(float) * 2, 3,
                     skyVertices, sizeof(skyVertices))) {
      error = "Nie udalo sie utworzyc bufora nieba";
      shutdown();
      return false;
   }

   if (!createBuffer(uiVbo_, GX2R_RESOURCE_BIND_VERTEX_BUFFER, sizeof(UIVertex), uiCapacity_, nullptr, 0)) {
      error = "Nie udalo sie utworzyc dynamicznego bufora UI";
      shutdown();
      return false;
   }
   if (!createBuffer(ropeVbo_, GX2R_RESOURCE_BIND_VERTEX_BUFFER, sizeof(SceneVertex), 1024, nullptr, 0) ||
       !createBuffer(ropeIbo_, GX2R_RESOURCE_BIND_INDEX_BUFFER, sizeof(uint16_t), 4096, nullptr, 0)) {
      error = "Nie udalo sie utworzyc dynamicznego bufora liny";
      shutdown();
      return false;
   }
   if (!initMudTexture()) {
      error = "Nie udalo sie utworzyc tekstury mudmapy";
      shutdown();
      return false;
   }

   initialized_ = true;
   return true;
}

bool Renderer::initMudTexture()
{
   std::memset(&mudTexture_, 0, sizeof(mudTexture_));
   GX2Surface &s = mudTexture_.surface;
   s.dim = GX2_SURFACE_DIM_TEXTURE_2D;
   s.width = MudMap::kRes;
   s.height = MudMap::kRes;
   s.depth = 1;
   s.mipLevels = 1;
   s.format = GX2_SURFACE_FORMAT_UNORM_R8;
   s.aa = GX2_AA_MODE1X;
   s.use = GX2_SURFACE_USE_TEXTURE;
   s.tileMode = GX2_TILE_MODE_LINEAR_ALIGNED;
   s.swizzle = 0;
   GX2CalcSurfaceSizeAndAlignment(&s);
   if (!GX2RCreateSurface(&s, kMudTextureFlags)) {
      return false;
   }
   mudTexture_.viewFirstMip = 0;
   mudTexture_.viewNumMips = 1;
   mudTexture_.viewFirstSlice = 0;
   mudTexture_.viewNumSlices = 1;
   mudTexture_.compMap = 0;
   GX2InitTextureRegs(&mudTexture_);
   GX2InitSampler(&mudSampler_, GX2_TEX_CLAMP_MODE_CLAMP, GX2_TEX_XY_FILTER_MODE_LINEAR);

   void *image = GX2RLockSurfaceEx(&s, 0, GX2R_RESOURCE_BIND_NONE);
   if (!image) return false;
   for (uint32_t row = 0; row < s.height; ++row) {
      std::memset(static_cast<uint8_t *>(image) + static_cast<size_t>(row) * s.pitch, 0, s.width);
   }
   GX2RUnlockSurfaceEx(&s, 0, GX2R_RESOURCE_BIND_NONE);
   mudTextureReady_ = true;
   return true;
}

void Renderer::updateMudTexture(const MudMap &mudMap)
{
   if (!mudTextureReady_) return;
   GX2Surface &s = mudTexture_.surface;
   void *image = GX2RLockSurfaceEx(&s, 0, GX2R_RESOURCE_BIND_NONE);
   if (!image) return;
   const uint8_t *src = mudMap.data();
   for (uint32_t row = 0; row < s.height; ++row) {
      std::memcpy(static_cast<uint8_t *>(image) + static_cast<size_t>(row) * s.pitch,
                  src + static_cast<size_t>(row) * MudMap::kRes, MudMap::kRes);
   }
   GX2RUnlockSurfaceEx(&s, 0, GX2R_RESOURCE_BIND_NONE);
}

void Renderer::destroyMudTexture()
{
   if (mudTextureReady_) {
      GX2RDestroySurfaceEx(&mudTexture_.surface, kMudTextureFlags);
   }
   std::memset(&mudTexture_, 0, sizeof(mudTexture_));
   mudTextureReady_ = false;
}

bool Renderer::uploadMesh(GX2RBuffer &vbo, GX2RBuffer &ibo, const Mesh3D &mesh, uint32_t &indexCount)
{
   if (mesh.vertices.empty() || mesh.indices.empty()) return false;
   indexCount = mesh.indexCount();
   if (!createBuffer(vbo, GX2R_RESOURCE_BIND_VERTEX_BUFFER, sizeof(SceneVertex),
                     static_cast<uint32_t>(mesh.vertices.size()), mesh.vertices.data(),
                     mesh.vertices.size() * sizeof(SceneVertex))) {
      return false;
   }
   if (!createBuffer(ibo, GX2R_RESOURCE_BIND_INDEX_BUFFER, sizeof(uint16_t),
                     static_cast<uint32_t>(mesh.indices.size()), mesh.indices.data(),
                     mesh.indices.size() * sizeof(uint16_t))) {
      destroyBuffer(vbo);
      return false;
   }
   return true;
}

void Renderer::shutdown()
{
   if (initialized_) {
      GX2DrawDone();
   }
   destroyMudTexture();
   destroyBuffer(ropeIbo_);
   destroyBuffer(ropeVbo_);
   destroyBuffer(uiVbo_);
   destroyBuffer(skyVbo_);
   for (int i = 0; i < MeshSlotCount; ++i) {
      destroyBuffer(meshIbo_[i]);
      destroyBuffer(meshVbo_[i]);
      meshIndexCount_[i] = 0;
   }
   ropeIndexCount_ = 0;

   WHBGfxFreeShaderGroup(&beamGroup_);
   WHBGfxFreeShaderGroup(&uiGroup_);
   WHBGfxFreeShaderGroup(&skyGroup_);
   WHBGfxFreeShaderGroup(&sceneGroup_);
   std::memset(&beamGroup_, 0, sizeof(beamGroup_));
   std::memset(&uiGroup_, 0, sizeof(uiGroup_));
   std::memset(&skyGroup_, 0, sizeof(skyGroup_));
   std::memset(&sceneGroup_, 0, sizeof(sceneGroup_));
   initialized_ = false;
}

void Renderer::drawSceneCall(const DrawCall &call)
{
   if (call.slot < 0 || call.slot >= MeshSlotCount || meshIndexCount_[call.slot] == 0) return;
   ObjectBlock obj{};
   obj.model = call.model;
   obj.tint = call.tint;
   obj.material = call.material;
   GX2SetVertexUniformBlock(1, sizeof(ObjectBlock), &obj);
   bindSceneAttributes(meshVbo_[call.slot]);
   GX2RDrawIndexed(GX2_PRIMITIVE_MODE_TRIANGLES, &meshIbo_[call.slot], GX2_INDEX_TYPE_U16,
                   meshIndexCount_[call.slot], 0, 0, 1);
}

void Renderer::renderTV(const SceneFrame &frame, const std::vector<UIVertex> *tvUiVertices)
{
   const CameraView &camera = frame.camera;
   const bool dusk = frame.dusk;

   const Vec3 sunDir = dusk ? normalize(Vec3{0.68f, 0.16f, 0.42f}) : kSunDirection;
   const float sunIntensity = dusk ? 0.72f : kSunIntensity;
   const Vec4 sunColor = dusk ? Vec4{1.00f, 0.48f, 0.25f, 1.0f} : kSunColor;
   const Vec4 skyColor = dusk ? Vec4{0.16f, 0.23f, 0.30f, 1.0f} : kSkyColor;
   const Vec4 groundColor = dusk ? Vec4{0.075f, 0.070f, 0.060f, 1.0f} : kGroundColor;
   const Vec4 fogColor = dusk ? Vec4{0.175f, 0.195f, 0.205f, 1.0f} : kFogColor;
   const float fogDensity = dusk ? 0.0175f : kFogDensity;
   const Vec4 fogParams = dusk ? Vec4{5.0f, fogDensity, 1.40f, 0.58f} : kFogParams;

   // --- Wspolne uniformy ------------------------------------------------
   SceneBlock scene{};
   scene.viewProj = camera.viewProjection;
   scene.cameraPos = Vec4{camera.eye.x, camera.eye.y, camera.eye.z, camera.time};
   scene.sunDir = Vec4{sunDir.x, sunDir.y, sunDir.z, sunIntensity};
   scene.sunColor = sunColor;
   scene.skyColor = skyColor;
   scene.groundColor = groundColor;
   scene.fogColor = Vec4{fogColor.x, fogColor.y, fogColor.z, fogDensity};
   scene.fogParams = fogParams;

   SkyBlock sky{};
   sky.camRight = Vec4{camera.right.x, camera.right.y, camera.right.z, camera.tanHalfFovX};
   sky.camUp = Vec4{camera.up.x, camera.up.y, camera.up.z, camera.tanHalfFovY};
   sky.camForward = Vec4{camera.forward.x, camera.forward.y, camera.forward.z, camera.aspect};
   sky.cameraPos = Vec4{camera.eye.x, camera.eye.y, camera.eye.z, camera.time};
   sky.sunDir = Vec4{sunDir.x, sunDir.y, sunDir.z, sunIntensity};
   sky.sunColor = dusk ? Vec4{1.00f, 0.42f, 0.20f, 1.0f} : Vec4{1.00f, 0.68f, 0.38f, 1.0f};
   sky.horizonColor = dusk ? Vec4{0.62f, 0.29f, 0.17f, 1.0f} : Vec4{0.78f, 0.50f, 0.31f, 1.0f};
   sky.zenithColor = dusk ? Vec4{0.028f, 0.060f, 0.140f, 1.0f} : Vec4{0.075f, 0.185f, 0.290f, 1.0f};
   sky.fogColor = dusk ? Vec4{0.20f, 0.205f, 0.205f, 1.0f} : Vec4{0.33f, 0.395f, 0.365f, 1.0f};

   if (frame.mudMap && frame.mudMap->dirty()) {
      updateMudTexture(*frame.mudMap);
   }

   WHBGfxBeginRenderTV();
   WHBGfxClearColor(fogColor.x, fogColor.y, fogColor.z, 1.0f);

   GX2SetShaderMode(GX2_SHADER_MODE_UNIFORM_BLOCK);
   GX2SetColorControl(GX2_LOGIC_OP_COPY, 0, FALSE, TRUE);

   // --- Niebo -------------------------------------------------------------
   GX2SetDepthOnlyControl(FALSE, FALSE, GX2_COMPARE_FUNC_ALWAYS);
   GX2SetCullOnlyControl(GX2_FRONT_FACE_CCW, FALSE, FALSE);
   GX2SetFetchShader(&skyGroup_.fetchShader);
   GX2SetVertexShader(skyGroup_.vertexShader);
   GX2SetPixelShader(skyGroup_.pixelShader);
   GX2SetPixelUniformBlock(0, sizeof(SkyBlock), &sky);
   GX2RSetAttributeBuffer(&skyVbo_, 0, sizeof(float) * 2, 0);
   GX2DrawEx(GX2_PRIMITIVE_MODE_TRIANGLES, 3, 0, 1);

   // --- Scena 3D ----------------------------------------------------------
   GX2SetDepthOnlyControl(TRUE, TRUE, GX2_COMPARE_FUNC_LEQUAL);
   GX2SetCullOnlyControl(GX2_FRONT_FACE_CCW, FALSE, TRUE);
   GX2SetFetchShader(&sceneGroup_.fetchShader);
   GX2SetVertexShader(sceneGroup_.vertexShader);
   GX2SetPixelShader(sceneGroup_.pixelShader);
   GX2SetVertexUniformBlock(0, sizeof(SceneBlock), &scene);
   GX2SetPixelUniformBlock(0, sizeof(SceneBlock), &scene);
   if (mudTextureReady_) {
      GX2SetPixelTexture(&mudTexture_, 2);
      GX2SetPixelSampler(&mudSampler_, 2);
   }

   for (const DrawCall &call : frame.calls) {
      if (call.slot == MeshBeam) continue;
      drawSceneCall(call);
   }

   // Lina wyciagarki (dynamiczny VBO).
   if (frame.rope && !frame.rope->empty() && frame.rope->vertices.size() <= 1024 && frame.rope->indices.size() <= 4096) {
      void *vptr = GX2RLockBufferEx(&ropeVbo_, GX2R_RESOURCE_BIND_NONE);
      void *iptr = GX2RLockBufferEx(&ropeIbo_, GX2R_RESOURCE_BIND_NONE);
      if (vptr && iptr) {
         std::memcpy(vptr, frame.rope->vertices.data(), frame.rope->vertices.size() * sizeof(SceneVertex));
         std::memcpy(iptr, frame.rope->indices.data(), frame.rope->indices.size() * sizeof(uint16_t));
         ropeIndexCount_ = frame.rope->indexCount();
      }
      if (vptr) GX2RUnlockBufferEx(&ropeVbo_, GX2R_RESOURCE_BIND_NONE);
      if (iptr) GX2RUnlockBufferEx(&ropeIbo_, GX2R_RESOURCE_BIND_NONE);
      if (ropeIndexCount_ > 0) {
         ObjectBlock ropeObj{};
         ropeObj.model = Mat4::identity();
         ropeObj.tint = Vec4{1.0f, 1.0f, 1.0f, 1.0f};
         ropeObj.material = Vec4{0.12f, 10.0f, 0.0f, 0.25f};
         GX2SetVertexUniformBlock(1, sizeof(ObjectBlock), &ropeObj);
         bindSceneAttributes(ropeVbo_);
         GX2RDrawIndexed(GX2_PRIMITIVE_MODE_TRIANGLES, &ropeIbo_, GX2_INDEX_TYPE_U16,
                         ropeIndexCount_, 0, 0, 1);
      }
   }

   // --- Reflektory (additive, bez zapisu glebi) ---------------------------
   bool anyBeam = false;
   for (const DrawCall &call : frame.calls) {
      if (call.slot == MeshBeam) { anyBeam = true; break; }
   }
   if (anyBeam && meshIndexCount_[MeshBeam] > 0) {
      GX2SetDepthOnlyControl(TRUE, FALSE, GX2_COMPARE_FUNC_LEQUAL);
      GX2SetCullOnlyControl(GX2_FRONT_FACE_CCW, FALSE, FALSE);
      GX2SetColorControl(GX2_LOGIC_OP_COPY, 1, FALSE, TRUE);
      GX2SetBlendControl(GX2_RENDER_TARGET_0,
                         GX2_BLEND_MODE_SRC_ALPHA, GX2_BLEND_MODE_ONE, GX2_BLEND_COMBINE_MODE_ADD,
                         TRUE, GX2_BLEND_MODE_ONE, GX2_BLEND_MODE_ONE, GX2_BLEND_COMBINE_MODE_ADD);
      GX2SetFetchShader(&beamGroup_.fetchShader);
      GX2SetVertexShader(beamGroup_.vertexShader);
      GX2SetPixelShader(beamGroup_.pixelShader);
      GX2SetVertexUniformBlock(0, sizeof(SceneBlock), &scene);
      for (const DrawCall &call : frame.calls) {
         if (call.slot != MeshBeam || meshIndexCount_[MeshBeam] == 0) continue;
         ObjectBlock obj{};
         obj.model = call.model;
         obj.tint = call.tint;
         obj.material = call.material;
         GX2SetVertexUniformBlock(1, sizeof(ObjectBlock), &obj);
         bindBeamAttributes(meshVbo_[MeshBeam]);
         GX2RDrawIndexed(GX2_PRIMITIVE_MODE_TRIANGLES, &meshIbo_[MeshBeam], GX2_INDEX_TYPE_U16,
                         meshIndexCount_[MeshBeam], 0, 0, 1);
      }
   }

   // --- HUD 2D na TV (ten sam shader ui.gsh co GamePad) -------------------
   if (tvUiVertices && !tvUiVertices->empty()) {
      drawUiVertices(*tvUiVertices);
   }

   WHBGfxFinishRenderTV();
}

void Renderer::drawUiVertices(const std::vector<UIVertex> &uiVertices)
{
   if (uiVertices.empty()) return;
   uint32_t count = static_cast<uint32_t>(uiVertices.size());
   if (count > uiCapacity_) count = uiCapacity_;
   void *ptr = GX2RLockBufferEx(&uiVbo_, GX2R_RESOURCE_BIND_NONE);
   if (!ptr) return;
   std::memcpy(ptr, uiVertices.data(), static_cast<size_t>(count) * sizeof(UIVertex));
   GX2RUnlockBufferEx(&uiVbo_, GX2R_RESOURCE_BIND_NONE);

   GX2SetShaderMode(GX2_SHADER_MODE_UNIFORM_REGISTER);
   GX2SetDepthOnlyControl(FALSE, FALSE, GX2_COMPARE_FUNC_ALWAYS);
   GX2SetCullOnlyControl(GX2_FRONT_FACE_CCW, FALSE, FALSE);
   GX2SetColorControl(GX2_LOGIC_OP_COPY, 1, FALSE, TRUE);
   GX2SetBlendControl(GX2_RENDER_TARGET_0,
                      GX2_BLEND_MODE_SRC_ALPHA, GX2_BLEND_MODE_INV_SRC_ALPHA, GX2_BLEND_COMBINE_MODE_ADD,
                      TRUE, GX2_BLEND_MODE_ONE, GX2_BLEND_MODE_ZERO, GX2_BLEND_COMBINE_MODE_ADD);
   GX2SetFetchShader(&uiGroup_.fetchShader);
   GX2SetVertexShader(uiGroup_.vertexShader);
   GX2SetPixelShader(uiGroup_.pixelShader);
   GX2RSetAttributeBuffer(&uiVbo_, 0, sizeof(UIVertex), offsetof(UIVertex, x));
   GX2RSetAttributeBuffer(&uiVbo_, 1, sizeof(UIVertex), offsetof(UIVertex, r));
   GX2DrawEx(GX2_PRIMITIVE_MODE_TRIANGLES, count, 0, 1);
}

void Renderer::renderDRC(const std::vector<UIVertex> &uiVertices)
{
   WHBGfxBeginRenderDRC();
   WHBGfxClearColor(0.030f, 0.062f, 0.052f, 1.0f);

   if (!uiVertices.empty()) {
      drawUiVertices(uiVertices);
   }

   WHBGfxFinishRenderDRC();
}

} // namespace swampu
