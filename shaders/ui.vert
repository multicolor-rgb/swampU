#version 450
// ============================================================================
//  SwampU — interfejs 2D GamePada (kolor na wierzcholek, bez tekstur).
// ============================================================================
layout(location = 0) in vec2 aPosition; // NDC
layout(location = 1) in vec4 aColor;

layout(location = 0) out vec4 vColor;

void main()
{
   gl_Position = vec4(aPosition, 0.0, 1.0);
   vColor = aColor;
}
