#version 450
layout(location = 0) in vec2 at;
layout(location = 0) out vec4 color_out;
layout(set = 2, binding = 0) uniform sampler2D picture;
void main() { color_out = vec4(texture(picture, at).rgb, 1); }
