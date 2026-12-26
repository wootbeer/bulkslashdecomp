#version 450
/* The finished picture at the window's size, each dot the average of what lies under it; then the player's colors */
layout(location = 0) out vec4 color_out;
layout(set = 2, binding = 0) uniform sampler2D picture;
layout(set = 3, binding = 0) uniform Frame {
    vec4 size;                              /* of the picture; how many of its dots for one here */
    vec4 look;                              /* exponent, contrast, brightness, saturation */
    vec4 lines;                             /* how many the Saturn has for one dot here, how dark between them; how much sharper */
};
vec3 seen(vec2 here)
{
    vec2 from = floor(here) * size.zw, to = min(from + size.zw, size.xy);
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
    return sum / max(all, 0.00001);
}

void main()
{
    vec3 sum = seen(gl_FragCoord.xy);
    if (lines.z > 0.0) {                    /* sharper, but never beyond what is next to it: no bright seams */
        vec2 most = floor(size.xy / size.zw) - 0.5;
        vec3 a = seen(min(gl_FragCoord.xy + vec2(1, 0), most)), b = seen(max(gl_FragCoord.xy - vec2(1, 0), vec2(0.5)));
        vec3 c = seen(min(gl_FragCoord.xy + vec2(0, 1), most)), d = seen(max(gl_FragCoord.xy - vec2(0, 1), vec2(0.5)));
        vec3 low = min(sum, min(min(a, b), min(c, d))), high = max(sum, max(max(a, b), max(c, d)));
        sum = clamp(sum + (sum * 4.0 - a - b - c - d) * lines.z, low, high);
    }
    vec3 c = pow(sum, vec3(look.x));
    c = (c - 0.5) * look.y + 0.5 + look.z;
    c = mix(vec3(dot(c, vec3(0.299, 0.587, 0.114))), c, look.w);
    if (lines.y > 0.0) {
        float at = fract(gl_FragCoord.y * lines.x) - 0.5;
        c *= 1.0 + lines.y * (0.35 - 4.0 * at * at);    /* bright in the middle of a line */
    }
    color_out = vec4(clamp(c, 0.0, 1.0), 1);
}
