#version 450
#extension GL_GOOGLE_include_directive : require
#include "space.glsl"
/* A stage's picture with darker corners, the light of explosions, and glow. The panels stay as they are */
layout(location = 0) in vec2 at;
layout(location = 0) out vec4 color_out;
layout(set = 2, binding = 0) uniform sampler2D picture;
layout(set = 2, binding = 1) uniform sampler2D scene;       /* what shines; how much of the dot isn't a panel */
layout(set = 2, binding = 2) uniform sampler2D places;
layout(set = 2, binding = 3) uniform sampler2D corners;
layout(set = 2, binding = 4) uniform sampler2D glow_near;
layout(set = 2, binding = 5) uniform sampler2D glow_wide;
layout(set = 2, binding = 6) uniform sampler2D world;       /* the picture without the panels, how much is water */

/* The corners' picture is smaller: from the dots around that are as far away */
float open_to_light(float z)
{
    vec2 size = vec2(textureSize(corners, 0)), p = at * size - 0.5;
    ivec2 first = ivec2(floor(p)) - 1, most = ivec2(size) - 1;
    float sum = 0.0, all = 0.0001;
    for (int i = 0; i < 16; i++) {
        ivec2 o = first + ivec2(i & 3, i >> 2);
        vec2 c = texelFetch(corners, clamp(o, ivec2(0), most), 0).rg, d = abs(vec2(o) - p) / 2.0;
        float w = max(1.0 - d.x, 0.0) * max(1.0 - d.y, 0.0) * max(1.0 - abs(c.g - z) / (z * 0.04 + 2.0), 0.0);
        sum += c.r * w;
        all += w;
    }
    return all > 0.001 ? sum / all : 1.0;
}

/* Ripples: how the water leans at a place of the world */
vec2 lean(vec2 p)
{
    vec2 sum = vec2(0);
    float a = 0.7, wide = 0.045;
    for (int i = 0; i < 5; i++) {
        vec2 to = vec2(cos(a), sin(a));
        sum += to * cos(dot(p, to) * wide + extra.y * (0.9 + 0.35 * float(i)) + float(i) * 1.7);
        a += 2.1;
        wide *= 1.55;
    }
    return sum * 0.2;
}

/* What the water at p mirrors: what the picture has along the way, or the sky */
vec3 mirrored(vec3 p, vec3 up, vec3 own, out float much)
{
    vec3 from = normalize(p), away = p - vec3(camera[0].w, camera[1].w, camera[2].w);
    vec3 east = vec3(camera[0].x, camera[1].x, camera[2].x), north = vec3(camera[0].z, camera[1].z, camera[2].z);
    vec2 l = lean(vec2(dot(away, east), dot(away, north))) * 0.055 * more.z / (1.0 + p.z / 900.0);
    vec3 n = normalize(up + east * l.x + north * l.y), d = reflect(from, n);
    float flat_by = 1.0 - max(dot(-from, up), 0.0), t = 6.0, was_t = 0.0, limit = 1e9;
    much = 0.14 + 0.66 * flat_by * flat_by * flat_by;
    d = normalize(d + up * max(0.01 - dot(d, up), 0.0));
    for (int i = 0; i < 44; i++) {
        vec3 q = p + d * t;
        vec2 there = q.z < 2.0 ? vec2(-1) : seen_at_place(q);
        if (there.x < 0.0 || there.x > 1.0 || there.y < 0.0 || there.y > 1.0) {
            limit = t;                      /* too far: something may still stand before the picture's edge */
            if (limit - was_t < 1.0 + 0.01 * t)
                break;
            t = (was_t + limit) * 0.5;
            continue;
        }
        vec4 kept = texture(places, there);
        if (kept.a > 0.5 && q.z > kept.z && q.z < kept.z + (t - was_t) * 1.5 + 12.0) {
            float a = was_t, b = t;
            for (int k = 0; k < 5; k++) {
                float m = (a + b) * 0.5;
                vec3 g = p + d * m;
                vec4 o = texture(places, seen_at_place(g));
                if (o.a > 0.5 && g.z > o.z)
                    b = m;
                else
                    a = m;
            }
            return texture(world, seen_at_place(p + d * b)).rgb;
        }
        was_t = t;
        t = min(t * 1.17 + 2.0, (t + limit) * 0.5);
    }
    /* the sky: of what is above the picture's edge the part below it, mirrored */
    if (d.z < 0.02 || up.y > -0.2)
        return own;
    vec2 sky = seen_at_place(d);
    sky.x = 1.0 - abs(1.0 - mod(sky.x, 2.0));
    float line = (-(up.z + up.x * (sky.x * screen.x - screen.z) / eye.x) / up.y * eye.x + screen.w) / screen.y;   /* the horizon */
    float high = min(line, 1.0) - 0.004;
    if (high < 0.02)
        return own;
    sky.y = high - abs(high - mod(sky.y, 2.0 * high));
    much *= smoothstep(0.02, 0.2, high) * smoothstep(0.02, 0.3, d.z);
    for (int i = 0; i < 8; i++) {           /* not a building before the sky: more and more to the sides of it */
        vec2 there = vec2(1.0 - abs(1.0 - mod(sky.x + ((i & 1) != 0 ? 0.11 : -0.11) * float(i), 2.0)), sky.y);
        if (texture(places, there).a < 0.5)
            return texture(world, there).rgb;
    }
    return own;
}

void main()
{
    vec4 w = texelFetch(world, ivec2(gl_FragCoord.xy), 0);
    vec3 c = w.rgb, normal;
    vec4 s = texelFetch(scene, ivec2(gl_FragCoord.xy), 0);
    vec3 p = place_of(texelFetch(places, ivec2(gl_FragCoord.xy), 0), at, normal);
    float dull = 1.0 - max(s.r, max(s.g, s.b));
    if (extra.x > 0.0 && w.a > 0.01 && p.z > 0.0 && texelFetch(places, ivec2(gl_FragCoord.xy), 0).a < 0.5) {
        float much;
        vec3 m = mirrored(p, normal, more.w > 0.5 ? vec3(0) : c, much);
        if (more.w > 0.5)                   /* a floor: what it mirrors comes on top of its own color */
            c += m * min(much * extra.x, 0.85) * (1.0 - c) * w.a;
        else
            c = mix(c, m, min(much * extra.x, 0.85) * w.a);
    }
    if (p.z > 0.0 && dull > 0.0) {
        vec3 light = vec3(0);
        if (eye.z > 0.0)
            c *= 1.0 - dull * eye.z * (1.0 - open_to_light(p.z));
        for (int i = 0; i < int(more.y); i++) {
            vec4 l = lights[i * 2];
            vec3 to = l.xyz - p;
            float d = length(to), near = max(1.0 - d / l.w, 0.0);
            light += lights[i * 2 + 1].rgb * near * near * (0.35 + 0.65 * max(dot(normal, to / max(d, 0.001)), 0.0));
        }
        light *= eye.w;
        c += dull * light * (c + 0.06);
    }
    if (more.x > 0.0)
        c += (1.0 - clamp(c, 0.0, 1.0)) * (1.0 - 0.6 * max(s.r, max(s.g, s.b))) * min(more.x * (texture(glow_near, at).rgb * 0.7 + texture(glow_wide, at).rgb * 1.6), 1.0);
    if (extra.w > 0.5)                      /* the panels over it again: only what changed is added */
        c = texelFetch(picture, ivec2(gl_FragCoord.xy), 0).rgb + s.a * (clamp(c, 0.0, 1.0) - w.rgb);
    color_out = vec4(c, 1);
}
