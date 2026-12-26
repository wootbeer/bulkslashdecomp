#version 450
/* The finished picture at the window's size, each dot the average of what lies under it; then the player's colors */
layout(location = 0) out vec4 color_out;
layout(set = 2, binding = 0) uniform sampler2D picture;
layout(set = 3, binding = 0) uniform Frame {
    vec4 size;                              /* of the picture; how many of its dots for one here */
    vec4 look;                              /* exponent, contrast, brightness, saturation */
    vec4 lines;                             /* how many the Saturn has for one dot here, how dark between them */
};
void main()
{
    vec2 from = floor(gl_FragCoord.xy) * size.zw, to = min(from + size.zw, size.xy);
    ivec2 first = ivec2(floor(from + 0.001)), last = ivec2(ceil(to - 0.001)) - 1;
    vec3 sum = vec3(0);
    float all = 0.0;
    for (int y = first.y; y <= last.y; y++)
        for (int x = first.x; x <= last.x; x++) {
            vec2 part = min(vec2(x, y) + 1.0, to) - max(vec2(x, y), from);
            float w = max(part.x, 0.0) * max(part.y, 0.0);
            sum += texelFetch(picture, ivec2(x, y), 0).rgb * w;
            all += w;
        }
    vec3 c = pow(sum / max(all, 0.00001), vec3(look.x));
    c = (c - 0.5) * look.y + 0.5 + look.z;
    c = mix(vec3(dot(c, vec3(0.299, 0.587, 0.114))), c, look.w);
    if (lines.y > 0.0) {
        float at = fract(gl_FragCoord.y * lines.x) - 0.5;
        c *= 1.0 + lines.y * (0.35 - 4.0 * at * at);    /* bright in the middle of a line */
    }
    color_out = vec4(clamp(c, 0.0, 1.0), 1);
}
