#version 450
/* Glow: 0: what shines, made small; 1: spread along one way */
layout(location = 0) in vec2 at;
layout(location = 0) out vec4 color_out;
layout(set = 2, binding = 0) uniform sampler2D picture;
layout(set = 3, binding = 0) uniform Frame { vec4 how; };       /* what to do; a step to the next dot */
void main()
{
    vec3 sum = vec3(0);
    if (how.x < 0.5) {
        for (int y = 0; y < 6; y++)
            for (int x = 0; x < 6; x++)
                sum += texture(picture, at + (vec2(x, y) - 2.5) / 6.0 * how.yz).rgb;
        color_out = vec4(sum / 36.0, 1);
        return;
    }
    float all = 0.0;
    for (int i = -8; i <= 8; i++) {
        float w = exp(-float(i * i) / 24.0);
        sum += texture(picture, at + how.yz * float(i)).rgb * w;
        all += w;
    }
    color_out = vec4(sum / all, 1);
}
