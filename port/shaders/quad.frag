#version 450
#extension GL_GOOGLE_include_directive : require
#define FIRST_BUFFER 0
#include "saturn.glsl"
/* A sprite or polygon of VDP1. What VDP2 later needs to know of each dot is settled here: its priority, its color
 * calculation ratio and what kind of dot it is. */
layout(location = 0) noperspective in vec2 unused;
layout(location = 1) in vec3 uvq;
layout(location = 2) in vec3 shade;
layout(location = 3) flat in uvec4 command;
layout(location = 0) out vec4 color_out;    /* times its weight, the weight */
layout(location = 1) out vec4 kind_out;     /* priority / 8, ratio / 32, flags / 8, 1 */
layout(location = 2) out vec4 cover_out;    /* how much of what is behind it hides */
layout(set = 3, binding = 0) uniform Frame { vec4 scale; uvec4 options; };

/* how many bits a dot has for priority, ratio and color, by sprite type (0 to 7; from 8 on they are 8 bits) */
void split(uint dot, out uint priority, out uint ratio, out uint number, out bool shadow)
{
    uint type = reg(0xE0u) & 15u;
    shadow = false;
    ratio = 0u;
    switch (type) {
    case 0u: priority = dot >> 14; ratio = dot >> 11 & 7u; number = dot & 0x7FFu; break;
    case 1u: priority = dot >> 13; ratio = dot >> 11 & 3u; number = dot & 0x7FFu; break;
    case 2u: shadow = (dot & 0x8000u) != 0u; priority = dot >> 14 & 1u; ratio = dot >> 11 & 7u; number = dot & 0x7FFu; break;
    case 3u: shadow = (dot & 0x8000u) != 0u; priority = dot >> 13 & 3u; ratio = dot >> 11 & 3u; number = dot & 0x7FFu; break;
    case 4u: shadow = (dot & 0x8000u) != 0u; priority = dot >> 13 & 3u; ratio = dot >> 10 & 7u; number = dot & 0x3FFu; break;
    case 5u: shadow = (dot & 0x8000u) != 0u; priority = dot >> 12 & 7u; ratio = dot >> 11 & 1u; number = dot & 0x7FFu; break;
    case 6u: shadow = (dot & 0x8000u) != 0u; priority = dot >> 12 & 7u; ratio = dot >> 10 & 3u; number = dot & 0x3FFu; break;
    case 7u: shadow = (dot & 0x8000u) != 0u; priority = dot >> 12 & 7u; ratio = dot >> 9 & 7u; number = dot & 0x1FFu; break;
    case 8u: priority = dot >> 7 & 1u; number = dot & 0x7Fu; break;
    case 9u: priority = dot >> 7 & 1u; ratio = dot >> 6 & 1u; number = dot & 0x3Fu; break;
    case 10u: priority = dot >> 6 & 3u; number = dot & 0x3Fu; break;
    case 11u: ratio = dot >> 6 & 3u; priority = 0u; number = dot & 0x3Fu; break;
    case 12u: priority = dot >> 7 & 1u; number = dot & 0xFFu; break;
    case 13u: priority = dot >> 7 & 1u; ratio = dot >> 6 & 1u; number = dot & 0xFFu; break;
    case 14u: priority = dot >> 6 & 3u; number = dot & 0xFFu; break;
    default: ratio = dot >> 6 & 3u; priority = 0u; number = dot & 0xFFu; break;
    }
}

void main()
{
    uint picture = command.x >> 16 << 3, size = command.x & 0xFFFFu, mode = command.y >> 16, bank = command.y & 0xFFFFu;
    uint kind = command.z & 15u, drawing = mode & 7u, format = mode >> 3 & 7u;
    uint dot;
    bool textured = kind < 4u;

    if (textured) {
        uint width = (size >> 8 & 63u) << 3, height = size & 255u;
        vec2 uv = uvq.xy / uvq.z;
        uint u = uint(clamp(uv.x * float(width), 0.0, float(width) - 0.01));
        uint v = uint(clamp(uv.y * float(height), 0.0, float(height) - 0.01));
        uint at = v * width + u;
        bool see_through = (mode & 64u) == 0u, ends = (mode & 128u) == 0u;
        if (width == 0u || height == 0u)
            discard;
        if (format < 2u) {
            uint b = vdp1_8(picture + (at >> 1));
            uint n = (at & 1u) != 0u ? b & 15u : b >> 4;
            if (n == 0u && see_through || n == 15u && ends)
                discard;
            dot = format == 0u ? (bank & 0xFFF0u) | n : vdp1_16((bank << 3) + n * 2u);
        } else if (format < 5u) {
            uint n = vdp1_8(picture + at), mask = format == 2u ? 63u : format == 3u ? 127u : 255u;
            if (n == 0u && see_through || n == 255u && ends)
                discard;
            dot = (bank & ~mask) | (n & mask);
        } else {
            dot = vdp1_16(picture + at * 2u);
            if (dot == 0x7FFFu && ends || (dot & 0x8000u) == 0u && see_through)
                discard;
        }
    } else
        dot = bank;

    if (drawing == 1u) {                    /* a shadow: only how much darker */
        color_out = kind_out = cover_out = vec4(0.5);
        return;
    }
    uint control = reg(0xE0u);
    bool rgb = (dot & 0x8000u) != 0u && (control & 32u) != 0u;
    uint priority = 0u, ratio = 0u, number = 0u;
    bool shadow = false;
    vec3 color;
    float weight = 1.0, cover = 1.0;

    if (rgb) {
        color = rgb555(dot);
        if (drawing >= 4u)
            color = clamp(color + shade, 0.0, 1.0);
    } else {
        split(dot, priority, ratio, number, shadow);
        if (number == 0u && !shadow)
            discard;
        color = color_of(number + ((reg(0xE4u) >> 4 & 7u) << 8));
        if (number == 0u && shadow || number == (0x7FEu & ((1u << 11) - 1u)) && (control & 15u) < 2u)
            shadow = true;
    }
    if (drawing == 2u || drawing == 6u)
        color *= 0.5;
    if (drawing == 3u || drawing == 7u)
        weight = 0.5;
    if ((mode & 256u) != 0u) {              /* a mesh: every second dot, or half as strong */
        if (options.x != 0u)
            weight = cover = 0.5;
        else if (((uint(gl_FragCoord.x / scale.z) ^ uint(gl_FragCoord.y / scale.w)) & 1u) != 0u)
            discard;
    }
    uint priorities = reg(0xF0u + (priority & 6u)), ratios = reg(0x100u + (ratio & 6u));
    uint level = priorities >> ((priority & 1u) * 8u) & 7u, strength = ratios >> ((ratio & 1u) * 8u) & 31u;
    uint flags = (rgb ? 1u : 0u) | (shadow ? 2u : 0u) | ((rest[number & 2047u] >> 24 & 1u) << 2);
    if (level == 0u)
        discard;
    color_out = vec4(color * weight, weight);
    kind_out = vec4(float(level) / 8.0, float(strength) / 32.0, float(flags) / 8.0, 1.0);
    cover_out = vec4(cover);
}
