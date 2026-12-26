#version 450
#extension GL_GOOGLE_include_directive : require
#include "space.glsl"
/* How much light the surroundings leave to each dot, and its distance */
layout(location = 0) in vec2 at;
layout(location = 0) out vec4 color_out;
layout(set = 2, binding = 0) uniform sampler2D places;
const float REACH = 70.0;
void main()
{
    vec3 normal, unused, p = place_of(texture(places, at), at, normal);
    if (p.z <= 0.0) {
        color_out = vec4(1, 0, 0, 0);
        return;
    }
    float turn = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) * 6.2831853, dark = 0.0;
    vec2 wide = min(REACH / p.z * eye.x / screen.xy, vec2(0.12, 0.2));
    for (int i = 0; i < 14; i++) {
        float far = (float(i) + 0.5) / 14.0, a = turn + float(i) * 2.399963;
        vec2 there = at + vec2(cos(a), sin(a)) * wide * sqrt(far);
        if (there.x < 0.0 || there.y < 0.0 || there.x > 1.0 || there.y > 1.0)
            continue;
        vec3 q = place_of(texture(places, there), there, unused);
        if (q.z <= 0.0)
            continue;
        vec3 d = q - p;
        float l = length(d);
        dark += max(dot(d / max(l, 0.001), normal) - 0.12 - p.z * 0.00005, 0.0) * smoothstep(REACH, REACH * 0.3, l);
    }
    dark = min(dark / 14.0 * 2.6, 1.0) * smoothstep(3500.0, 1500.0, p.z);
    color_out = vec4(1.0 - dark, p.z, 0, 0);
}
