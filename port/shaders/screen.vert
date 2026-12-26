#version 450
layout(location = 0) out vec2 at;
void main()
{
    at = vec2(float((gl_VertexIndex & 1) * 2), float((gl_VertexIndex >> 1) * 2));
    gl_Position = vec4(at * vec2(2, -2) + vec2(-1, 1), 0, 1);
}
