/* Where the dots of a stage's picture are, in the camera's space: x to the right, y down, z away */
layout(set = 3, binding = 0) uniform Space {
    vec4 screen;                            /* dots across and down, the middle of the view in them */
    vec4 eye;                               /* the screen's distance, 1 if there is a ground, how strong: corners, light */
    vec4 ground;                            /* its normal, and how far along it */
    vec4 more;                              /* glow, how many lights, how large ripples are, 1: a floor, no water */
    vec4 lights[64];                        /* place and reach, color */
    vec4 camera[3];                         /* from the world to the camera's space */
    vec4 was[3];                            /* from the camera's space to that of the game's frame before */
    vec4 extra;                             /* how strong the water mirrors, the time in seconds, blur, 1: the last pass */
};
vec2 seen_at_place(vec3 p) { return (p.xy / p.z * eye.x + screen.zw) / screen.xy; }
vec3 ray(vec2 at) { return vec3((at * screen.xy - screen.zw) / eye.x, 1); }

/* The place of a dot, z 0: nothing is there; and which way its surface looks */
vec3 place_of(vec4 kept, vec2 at, out vec3 normal)
{
    vec3 r = ray(at);
    normal = vec3(0, 0, -1);
    if (kept.a > 0.5) {
        normal = vec3(kept.xy, -sqrt(max(1.0 - dot(kept.xy, kept.xy), 0.0)));
        return r * kept.z;
    }
    float down = dot(ground.xyz, r), z = ground.w / (abs(down) > 0.00001 ? down : 0.00001);
    if (eye.y < 0.5 || z <= 0.0 || z > 60000.0)
        return vec3(0);
    normal = down > 0.0 ? -ground.xyz : ground.xyz;
    return r * z;
}
