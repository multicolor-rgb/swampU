#version 450
// SwampU — miekkie wygaszanie stozka swiatla wiazki.
layout(location = 0) in vec3 vColor;
layout(location = 1) in vec2 vUV;
layout(location = 0) out vec4 outColor;

void main()
{
   float fade = pow(clamp(1.0 - vUV.x, 0.0, 1.0), 1.55);
   float nearFade = smoothstep(0.0, 0.08, vUV.x + 0.02);
   float a = fade * nearFade * 0.34;
   outColor = vec4(vColor * (0.85 + 0.35 * fade), a);
}
