#version 450
#extension GL_GOOGLE_include_directive : require
#include "space.glsl"
/* Motion blur: each dot is spread along the way it moved in a part of the game's frame. What stays where it is on the
 * screen, as the player's machine, is sharp, and doesn't spread over what is behind it */
layout(location = 0) in vec2 at;
layout(location = 0) out vec4 color_out;
layout(set = 2, binding = 0) uniform sampler2D picture;     /* with the panels */
layout(set = 2, binding = 1) uniform sampler2D scene;
layout(set = 2, binding = 2) uniform sampler2D places;
layout(set = 2, binding = 3) uniform sampler2D speeds;
layout(set = 2, binding = 4) uniform sampler2D world;       /* without the panels, before the other effects */
layout(set = 2, binding = 5) uniform sampler2D seen;        /* and after them */
void main()
{
    ivec2 dot_at = ivec2(gl_FragCoord.xy);
    vec4 kept = texelFetch(places, dot_at, 0), own = texelFetch(speeds, dot_at, 0), s = texelFetch(scene, dot_at, 0);
    vec2 way;
    if (own.a > 0.5)
        way = own.xy / screen.xy;
    else {                                  /* the ground, or the sky: far enough that only turning counts */
        vec3 normal, p = place_of(vec4(0), at, normal);
        float here = p.z > 0.0 ? 1.0 : 0.0;
        vec4 q = vec4(here > 0.0 ? p : ray(at), here);
        vec3 before = vec3(dot(was[0], q), dot(was[1], q), dot(was[2], q));
        way = before.z > 0.001 ? at - seen_at_place(before) : vec2(0);
    }
    way *= extra.z;
    float far = length(way * vec2(screen.x / screen.y, 1));
    way *= min(1.0, 0.07 / max(far, 0.00001));
    vec3 c = texelFetch(seen, dot_at, 0).rgb;
    if (far * screen.y > 0.4) {
        float turn = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))), all = 1.0;
        vec3 sum = c;
        for (int i = 0; i < 14; i++) {
            vec2 there = at + way * ((float(i) + turn) / 14.0 - 0.5);
            if (there.x < 0.0 || there.y < 0.0 || there.x > 1.0 || there.y > 1.0)
                continue;
            vec4 o = texture(speeds, there);
            if (o.a > 0.5 && length(o.xy / screen.xy) * extra.z < length(way) * 0.5)
                continue;
            sum += texture(seen, there).rgb;
            all += 1.0;
        }
        c = sum / all;
    }
    color_out = vec4(texelFetch(picture, dot_at, 0).rgb + s.a * (c - texelFetch(world, dot_at, 0).rgb), 1);
}
