/* What both shaders read: a copy of the Saturn's video memory, high byte first as it was */
layout(std430, set = 2, binding = FIRST_BUFFER) readonly buffer Vdp1 { uint vdp1[]; };
layout(std430, set = 2, binding = FIRST_BUFFER + 1) readonly buffer Vdp2 { uint vdp2[]; };
/* the colors, 2048 of them as 0x00BBGGRR, then VDP2's registers one to each place */
layout(std430, set = 2, binding = FIRST_BUFFER + 2) readonly buffer Rest { uint rest[]; };

uint half_of(uint word, uint at) { return (at & 2u) != 0u ? (word >> 24 & 255u) | (word >> 8 & 0xFF00u)
                                                          : (word >> 8 & 255u) | (word << 8 & 0xFF00u); }
uint vdp1_16(uint at) { return half_of(vdp1[at >> 2 & 0x1FFFFu], at); }
uint vdp1_8(uint at) { return vdp1[at >> 2 & 0x1FFFFu] >> ((at & 3u) * 8u) & 255u; }
uint vdp2_16(uint at) { return half_of(vdp2[at >> 2 & 0x1FFFFu], at); }
uint vdp2_8(uint at) { return vdp2[at >> 2 & 0x1FFFFu] >> ((at & 3u) * 8u) & 255u; }
uint vdp2_32(uint at) { return vdp2_16(at) << 16 | vdp2_16(at + 2u); }
uint reg(uint at) { return rest[2048u + (at >> 1)]; }

vec3 rgb555(uint c) { return vec3(float(c & 31u), float(c >> 5 & 31u), float(c >> 10 & 31u)) / 31.0; }
vec3 color_of(uint number) { uint c = rest[number & 2047u];
                             return vec3(float(c & 255u), float(c >> 8 & 255u), float(c >> 16 & 255u)) / 255.0; }
