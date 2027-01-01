#version 450
// ============================================================================
//  SwampU — pelnoekranowe niebo (trojkat w clip-space, bez bufora wierzcholkow
//  po stronie GPU: 3 wierzcholki w malym VBO).
// ============================================================================
layout(location = 0) in vec2 aPosition;

layout(location = 0) out vec2 vNdc;

void main()
{
   vNdc = aPosition;
   gl_Position = vec4(aPosition, 1.0, 1.0);
}
