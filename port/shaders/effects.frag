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

void main()
{
    vec3 c = texelFetch(picture, ivec2(gl_FragCoord.xy), 0).rgb, normal;
    vec4 s = texelFetch(scene, ivec2(gl_FragCoord.xy), 0);
    vec3 p = place_of(texelFetch(places, ivec2(gl_FragCoord.xy), 0), at, normal);
    float dull = s.a * (1.0 - max(s.r, max(s.g, s.b)));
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
        c += (1.0 - clamp(c, 0.0, 1.0)) * (s.a - 0.6 * max(s.r, max(s.g, s.b))) * min(more.x * (texture(glow_near, at).rgb * 0.7 + texture(glow_wide, at).rgb * 1.6), 1.0);
    color_out = vec4(c, 1);
}
