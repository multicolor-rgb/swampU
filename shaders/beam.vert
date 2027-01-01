#version 450
// SwampU — snop swiatla reflektora (additive, bez zapisu glebi).
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aColor;
layout(location = 2) in vec2 aUV;

layout(binding = 0, std140) uniform Scene
{
   mat4 uViewProj;
   vec4 uCameraPos;
   vec4 uSunDir;
   vec4 uSunColor;
   vec4 uSkyColor;
   vec4 uGroundColor;
   vec4 uFogColor;
   vec4 uFogParams;
};

layout(binding = 1, std140) uniform Object
{
   mat4 uModel;
   vec4 uTint;
   vec4 uMaterial;
};

layout(location = 0) out vec3 vColor;
layout(location = 1) out vec2 vUV;

void main()
{
   vec4 world = uModel * vec4(aPosition, 1.0);
   vColor = aColor * uTint.rgb;
   vUV = aUV;
   gl_Position = uViewProj * world;
}
