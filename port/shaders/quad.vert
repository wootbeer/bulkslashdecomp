#version 450
layout(location = 0) in vec4 place;         /* clip space */
layout(location = 1) in vec3 texture_at;    /* with the third the pair is divided by */
layout(location = 2) in vec3 shade;
layout(location = 3) in uvec4 command;      /* picture | size, mode | color, how it is drawn */
layout(location = 4) in vec3 seen_at;       /* in the camera's space */
layout(location = 5) in vec2 speed;         /* how far it moved on the screen since the frame before */
layout(location = 4) out vec2 speed_out;
layout(location = 0) out vec3 seen_out;
layout(location = 1) out vec3 uvq;
layout(location = 2) out vec3 shade_out;
layout(location = 3) flat out uvec4 command_out;
void main()
{
    gl_Position = place;
    seen_out = seen_at;
    uvq = texture_at;
    shade_out = shade;
    command_out = command;
    speed_out = speed;
}
