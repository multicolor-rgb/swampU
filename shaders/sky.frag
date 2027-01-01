#version 450
// ============================================================================
//  SwampU — proceduralne niebo: gradient, cieple slonce, chmury i mgla
//  horyzontalna. Kolorystyka: cieply zmierzch + chlodny blekit bagien.
// ============================================================================
layout(location = 0) in vec2 vNdc;

layout(location = 0) out vec4 outColor;

layout(binding = 0, std140) uniform Sky
{
   vec4 uCamRight;    // xyz = os prawa, w = tan(fovX/2)
   vec4 uCamUp;       // xyz = os gora,  w = tan(fovY/2)
   vec4 uCamForward;  // xyz = przod,   w = aspect
   vec4 uCameraPos;   // xyz = pozycja, w = czas
   vec4 uSunDir;      // xyz = kierunek DO slonca, w = intensywnosc
   vec4 uSunColor;    // rgb
   vec4 uHorizonColor;// rgb
   vec4 uZenithColor; // rgb
   vec4 uFogColor;    // rgb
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
   vec3 dir = normalize(uCamForward.xyz
                      + uCamRight.xyz * (vNdc.x * uCamRight.w)
                      + uCamUp.xyz * (vNdc.y * uCamUp.w));

   float t = pow(clamp(dir.y * 1.12 + 0.06, 0.0, 1.0), 0.58);
   vec3 sky = mix(uHorizonColor.rgb, uZenithColor.rgb, t);

   // Chmury: rzutowanie kierunku na "plaszczyzne" nieba + dryf w czasie.
   vec2 cp = dir.xz / (max(dir.y, 0.0) + 0.20) * 0.62;
   cp += vec2(uCameraPos.w * 0.006, uCameraPos.w * 0.002);
   float c1 = valueNoise(cp);
   float c2 = valueNoise(cp * 2.35 + vec2(4.1, 1.7));
   float cloudShape = c1 * 0.68 + c2 * 0.42;
   float clouds = smoothstep(0.52, 0.86, cloudShape) * smoothstep(0.015, 0.22, dir.y);
   vec3 cloudLit = mix(vec3(0.46, 0.50, 0.52), uHorizonColor.rgb, 0.45) + uSunColor.rgb * 0.22;
   sky = mix(sky, cloudLit, clouds * 0.62);

   // Slonce: tarcza + dwie poswiaty.
   float sd = max(dot(dir, normalize(uSunDir.xyz)), 0.0);
   float disc = smoothstep(0.9990, 0.99965, sd);
   float halo = pow(sd, 64.0) * 0.55 + pow(sd, 6.0) * 0.16;
   sky += uSunColor.rgb * uSunDir.w * (halo + disc * 2.4);

   // Mgla przy horyzoncie i ponizej linii horyzontu.
   float haze = 1.0 - smoothstep(-0.02, 0.17, dir.y);
   sky = mix(sky, uFogColor.rgb, haze * 0.88);

   outColor = vec4(sky, 1.0);
}
