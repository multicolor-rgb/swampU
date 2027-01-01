#version 450
// ============================================================================
//  SwampU — shader sceny 3D (teren + pojazd). Uniform blocks (std140).
//  binding 0: Scene  (wspolne dla VS/PS)
//  binding 1: Object (tylko VS, macierz modelu i material)
// ============================================================================
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;
layout(location = 3) in vec2 aUV;

layout(binding = 0, std140) uniform Scene
{
   mat4 uViewProj;
   vec4 uCameraPos;    // xyz = pozycja kamery, w = czas
   vec4 uSunDir;       // xyz = kierunek DO slonca, w = intensywnosc
   vec4 uSunColor;     // rgb
   vec4 uSkyColor;     // rgb
   vec4 uGroundColor;  // rgb
   vec4 uFogColor;     // rgb, w = gestosc
   vec4 uFogParams;    // x = start, y = gestosc, z = potega, w = globalna wilgoc
};

layout(binding = 1, std140) uniform Object
{
   mat4 uModel;
   vec4 uTint;         // rgb = tint, a = rezerwa
   vec4 uMaterial;     // x = spec, y = shininess, z = proceduralny detal, w = wilgoc
};

layout(location = 0) out vec3 vWorldPos;
layout(location = 1) out vec3 vNormal;
layout(location = 2) out vec3 vColor;
layout(location = 3) out vec2 vUV;
layout(location = 4) out vec4 vMaterial;

void main()
{
   vec4 world = uModel * vec4(aPosition, 1.0);
   vWorldPos = world.xyz;
   vNormal = mat3(uModel) * aNormal;
   vColor = aColor * uTint.rgb;
   vUV = aUV;
   vMaterial = uMaterial;
   gl_Position = uViewProj * world;
}
