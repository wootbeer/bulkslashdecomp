#version 450
layout(location = 0) in vec4 place;         /* clip space */
layout(location = 1) in vec3 texture_at;    /* with the third the pair is divided by */
layout(location = 2) in vec3 shade;
layout(location = 3) in uvec4 command;      /* picture | size, mode | color, how it is drawn */
layout(location = 0) noperspective out vec2 unused;
layout(location = 1) out vec3 uvq;
layout(location = 2) out vec3 shade_out;
layout(location = 3) flat out uvec4 command_out;
void main()
{
    gl_Position = place;
    unused = vec2(0);
    uvq = texture_at;
    shade_out = shade;
    command_out = command;
}
