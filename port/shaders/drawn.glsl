/* Pixel art drawn anew: where the dots make a slanted edge, the corner of a dot takes the color of the dots beyond it.
 * It goes by the rule of Hyllian's xBR: an edge runs where the colors along it are more alike than those across it.
 * dot_color() is for the file that includes this: a dot's color, and whether there is one. */
vec4 dot_color(ivec2 p);

float apart(vec4 a, vec4 b)
{
    if (a.a < 0.5 || b.a < 0.5)
        return a.a < 0.5 && b.a < 0.5 ? 0.0 : 1.0;
    vec3 d = a.rgb - b.rgb;
    float y = dot(d, vec3(0.299, 0.587, 0.114));
    return abs(y) + 0.15 * (abs(d.r - y) + abs(d.b - y));
}

/* Which dot gives the place p its color besides its own, and how much of it; soft: how wide one dot of the screen is */
float drawn(vec2 p, float soft, out ivec2 other)
{
    ivec2 e = ivec2(floor(p)), s;
    vec2 f = fract(p) - 0.5;
    s = ivec2(f.x < 0.0 ? -1 : 1, f.y < 0.0 ? -1 : 1);     /* toward the nearest corner */
    f = abs(f);
    other = e;
    ivec2 x = ivec2(s.x, 0), y = ivec2(0, s.y);
    vec4 E = dot_color(e), F = dot_color(e + x), H = dot_color(e + y), I = dot_color(e + s);
    if (apart(E, F) < 0.02 || apart(E, H) < 0.02)
        return 0.0;
    vec4 B = dot_color(e - y), D = dot_color(e - x), C = dot_color(e + x - y), G = dot_color(e - x + y);
    vec4 F4 = dot_color(e + 2 * x), H5 = dot_color(e + 2 * y), I4 = dot_color(e + s + x), I5 = dot_color(e + s + y);
    float along = apart(E, C) + apart(E, G) + apart(I, F4) + apart(I, H5) + 4.0 * apart(H, F);
    float across = apart(H, D) + apart(H, I5) + apart(F, I4) + apart(F, B) + 4.0 * apart(E, I);
    if (along >= across)
        return 0.0;
    other = apart(E, F) <= apart(E, H) ? e + x : e + y;
    float flat_by = apart(F, G), steep_by = apart(H, C), over = f.x + f.y - 0.5;       /* over the line at 45 degrees */
    if (2.0 * flat_by <= steep_by && apart(E, G) > 0.02 && apart(D, G) > 0.02)
        over = max(over, (0.5 * f.x + f.y - 0.5) * 0.9);
    if (flat_by >= 2.0 * steep_by && apart(E, C) > 0.02 && apart(B, C) > 0.02)
        over = max(over, (f.x + 0.5 * f.y - 0.5) * 0.9);
    return smoothstep(-0.5, 0.5, over / max(soft, 0.02));
}
