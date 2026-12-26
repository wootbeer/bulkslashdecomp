#version 450
/* Many dots into one: smooth edges */
layout(location = 0) out vec4 color_out;
layout(set = 2, binding = 0) uniform sampler2D picture;
layout(set = 3, binding = 0) uniform Frame { ivec4 times; };
void main()
{
    ivec2 from = ivec2(gl_FragCoord.xy) * times.x;
    vec3 sum = vec3(0);
    for (int y = 0; y < times.x; y++)
        for (int x = 0; x < times.x; x++)
            sum += texelFetch(picture, from + ivec2(x, y), 0).rgb;
    color_out = vec4(sum / float(times.x * times.x), 1);
}
