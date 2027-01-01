#version 450
// ============================================================================
//  SwampU — oswietlenie sceny: cieple slonce + chlodne niebo bagienne,
//  mokry polysk Blinn-Phong, proceduralna faktura terenu i gesta mgla.
// ============================================================================
layout(location = 0) in vec3 vWorldPos;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec3 vColor;
layout(location = 3) in vec2 vUV;
layout(location = 4) in vec4 vMaterial;

layout(location = 0) out vec4 outColor;

layout(binding = 2) uniform sampler2D uMudMap;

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

float hash21(vec2 p)
{
   p = fract(p * vec2(123.34, 456.21));
   p += dot(p, p + 45.32);
   return fract(p.x * p.y);
}

float valueNoise(vec2 p)
{
   vec2 i = floor(p);
   vec2 f = fract(p);
   f = f * f * (3.0 - 2.0 * f);
   float a = hash21(i);
   float b = hash21(i + vec2(1.0, 0.0));
   float c = hash21(i + vec2(0.0, 1.0));
   float d = hash21(i + vec2(1.0, 1.0));
   return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

void main()
{
   vec3 N = normalize(vNormal);
   vec3 L = normalize(uSunDir.xyz);
   vec3 toCam = uCameraPos.xyz - vWorldPos;
   float dist = length(toCam);
   vec3 V = toCam / max(dist, 0.001);

   // Proceduralna faktura: dwa przebiegi taniego value-noise (tylko teren).
   float detail = clamp(vMaterial.z, 0.0, 1.0);
   float n1 = valueNoise(vWorldPos.xz * 0.42 + vec2(3.1, 7.7));
   float n2 = valueNoise(vWorldPos.xz * 1.65 + vec2(vWorldPos.y * 0.7, 1.3));
   float variation = mix(1.0, mix(0.76, 1.18, n1) * mix(0.90, 1.08, n2), detail);
   vec3 base = vColor * variation;

   // Trwale koleiny/bloto z mudmapy (tylko teren, detal > 0.5).
   float mudMask = texture(uMudMap, vUV).r * step(0.5, detail);
   base = mix(base, base * vec3(0.34, 0.275, 0.215), mudMask * 0.88);

   // Mokry teren i kaluze: nizsze partie sa ciemniejsze i mocniej blyszcza.
   float puddle = clamp((-vWorldPos.y - 0.35) * 0.45, 0.0, 1.0) * detail;
   float wet = clamp(vMaterial.w + puddle + mudMask * 0.85, 0.0, 1.0);
   base *= mix(1.0, 0.62, wet * 0.55);

   // Oswietlenie: polprzewodnikowe NdotL + hemisferyczny ambient.
   float ndl = max(dot(N, L), 0.0);
   float wrap = ndl * 0.86 + 0.14;
   vec3 hemi = mix(uGroundColor.rgb, uSkyColor.rgb, clamp(N.y * 0.5 + 0.5, 0.0, 1.0));

   // Blinn-Phong (mokry polysk).
   vec3 H = normalize(L + V);
   float shininess = max(vMaterial.y, 1.0);
   float spec = pow(max(dot(N, H), 0.0), shininess) * vMaterial.x * (0.30 + wet * 1.35);
   float rim = pow(1.0 - max(dot(N, V), 0.0), 3.0) * 0.16 * wet;

   vec3 color = base * (hemi * 0.95 + uSunColor.rgb * wrap * uSunDir.w)
              + uSunColor.rgb * spec
              + uSkyColor.rgb * rim;
   color *= 1.18;

   // Mgla bagienna: gesta, zalezna od odleglosci i wysokosci.
   float fogDist = max(dist - uFogParams.x, 0.0);
   float fog = 1.0 - exp(-fogDist * uFogParams.y);
   fog = pow(clamp(fog, 0.0, 1.0), max(uFogParams.z, 0.1));
   float lowFog = clamp(1.0 - (vWorldPos.y + 1.5) * 0.055, 0.82, 1.20);
   fog = clamp(fog * lowFog, 0.0, 0.97);
   color = mix(color, uFogColor.rgb, fog);

   outColor = vec4(color, 1.0);
}
