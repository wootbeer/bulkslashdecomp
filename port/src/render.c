/* The picture, drawn by the graphics card with SDL's GPU interface at whatever size the window has.
 *
 * The Saturn's video memory, colors and registers are given to the shaders as they are (port/shaders). First VDP1's
 * sprites and polygons are drawn into three pictures: colors, what kind each dot is, and how much it covers. Then one
 * pass over the screen does VDP2's work: the scroll screens, the turning one, priorities, windows, color calculation. */
#include <math.h>
#include <stdlib.h>
#include "main.h"
#include "shaders.h"

enum { VRAM = 0x80000, REST = 2048 + 0x120 / 2, REGISTERS = 0x05F80000, COLORS = 0x05F00000, MOST_FRAMES = 2 };

typedef struct {
    float place[4], texture[3], shade[3];
    Uint32 command[4];
} Vertex;

typedef struct {
    Uint32 first, count;
    int window, shadow;
} Batch;

static SDL_GPUDevice *gpu;
static SDL_Window *window;
static SDL_GPUGraphicsPipeline *quad_pipeline, *shadow_pipeline, *screen_pipeline, *smaller_pipeline, *menu_pipeline, *copy_pipeline;
static SDL_GPUBuffer *vdp1_buffer, *vdp2_buffer, *rest_buffer, *vertex_buffer;
static SDL_GPUTransferBuffer *upload;
static SDL_GPUTexture *targets[3], *drawn, *output, *menu_texture;     /* drawn: with `sampling` dots for each of output's */
static SDL_GPUSampler *sampler;
static int width, height, sampling;     /* width and height: of the output */
static int alone_width, alone_height;   /* without a window */
static int fresh;                       /* the game made something new since the last picture */
static float part;                      /* the way from the frame before to this one, 0 to 1 */
static Vertex *vertices;
static int vertex_count, vertex_room, buffer_room;
static Batch *batches;
static int batch_count, batch_room;

static const SDL_GPUTextureFormat formats[3] = { SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT,
    SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_TEXTUREFORMAT_R8_UNORM };
static const SDL_GPUTextureFormat output_format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

static void *check(void *made, const char *what)
{
    if (!made)
        fail("%s: %s", what, SDL_GetError());
    return made;
}

static SDL_GPUShader *shader(const Uint32 *code, size_t size, int fragment, int samplers, int buffers, int uniforms)
{
    SDL_GPUShaderCreateInfo info;

    SDL_zero(info);
    info.code = (const Uint8 *)code;
    info.code_size = size;
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = fragment ? SDL_GPU_SHADERSTAGE_FRAGMENT : SDL_GPU_SHADERSTAGE_VERTEX;
    info.num_samplers = (Uint32)samplers;
    info.num_storage_buffers = (Uint32)buffers;
    info.num_uniform_buffers = (Uint32)uniforms;
    return check(SDL_CreateGPUShader(gpu, &info), "A shader can't be used");
}
#define SHADER(name, ...) shader(name, sizeof name, __VA_ARGS__)

static SDL_GPUBuffer *buffer(Uint32 size, SDL_GPUBufferUsageFlags usage)
{
    SDL_GPUBufferCreateInfo info;

    SDL_zero(info);
    info.size = size;
    info.usage = usage;
    return check(SDL_CreateGPUBuffer(gpu, &info), "Not enough video memory");
}

static void make_quad_pipelines(void)
{
    static const SDL_GPUVertexAttribute attributes[] = {
        { 0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 0 },
        { 1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 16 },
        { 2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 28 },
        { 3, 0, SDL_GPU_VERTEXELEMENTFORMAT_UINT4, 40 },
    };
    SDL_GPUVertexBufferDescription one = { 0, sizeof(Vertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0 };
    SDL_GPUGraphicsPipelineCreateInfo info;
    SDL_GPUColorTargetDescription to[3];
    SDL_GPUShader *v = SHADER(quad_vert, 0, 0, 0, 0), *f = SHADER(quad_frag, 1, 0, 3, 1);
    int i;

    SDL_zero(info);
    SDL_zeroa(to);
    for (i = 0; i < 3; i++) {
        SDL_GPUColorTargetBlendState *b = &to[i].blend_state;
        to[i].format = formats[i];
        b->enable_blend = i != 1;
        b->src_color_blendfactor = b->src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        b->dst_color_blendfactor = b->dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        b->color_blend_op = b->alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    }
    info.vertex_shader = v;
    info.fragment_shader = f;
    info.vertex_input_state.vertex_buffer_descriptions = &one;
    info.vertex_input_state.num_vertex_buffers = 1;
    info.vertex_input_state.vertex_attributes = attributes;
    info.vertex_input_state.num_vertex_attributes = 4;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.enable_depth_clip = true;
    info.target_info.color_target_descriptions = to;
    info.target_info.num_color_targets = 3;
    quad_pipeline = check(SDL_CreateGPUGraphicsPipeline(gpu, &info), "The graphics card can't draw this");

    /* a shadow: what is there gets darker */
    to[0].blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
    to[0].blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
    to[0].blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    for (i = 1; i < 3; i++)
        to[i].blend_state.enable_color_write_mask = true;       /* and nothing is written */
    shadow_pipeline = check(SDL_CreateGPUGraphicsPipeline(gpu, &info), "The graphics card can't draw this");
    SDL_ReleaseGPUShader(gpu, v);
    SDL_ReleaseGPUShader(gpu, f);
}

static SDL_GPUGraphicsPipeline *screen_wide(SDL_GPUShader *f, SDL_GPUTextureFormat format, int over)
{
    SDL_GPUGraphicsPipelineCreateInfo info;
    SDL_GPUColorTargetDescription to;
    SDL_GPUShader *v = SHADER(screen_vert, 0, 0, 0, 0);
    SDL_GPUGraphicsPipeline *made;

    SDL_zero(info);
    SDL_zero(to);
    to.format = format;
    if (over) {                             /* what is there shows through it */
        to.blend_state.enable_blend = true;
        to.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        to.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        to.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        to.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        to.blend_state.color_blend_op = to.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    }
    info.vertex_shader = v;
    info.fragment_shader = f;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.target_info.color_target_descriptions = &to;
    info.target_info.num_color_targets = 1;
    made = check(SDL_CreateGPUGraphicsPipeline(gpu, &info), "The graphics card can't draw this");
    SDL_ReleaseGPUShader(gpu, v);
    SDL_ReleaseGPUShader(gpu, f);
    return made;
}

int render_init(SDL_Window *w, int without_x, int without_y)
{
    SDL_GPUSamplerCreateInfo nearest;
    SDL_GPUTransferBufferCreateInfo t;

    window = w;
    alone_width = without_x;
    alone_height = without_y;
    gpu = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
    if (!gpu)
        return 0;
    if (window && !SDL_ClaimWindowForGPUDevice(gpu, window))
        return 0;
    make_quad_pipelines();
    screen_pipeline = screen_wide(SHADER(vdp2_frag, 1, 3, 3, 1), output_format, 0);
    smaller_pipeline = screen_wide(SHADER(smaller_frag, 1, 1, 0, 1), output_format, 0);
    menu_pipeline = screen_wide(SHADER(copy_frag, 1, 1, 0, 0), output_format, 1);
    if (window)
        copy_pipeline = screen_wide(SHADER(copy_frag, 1, 1, 0, 0), SDL_GetGPUSwapchainTextureFormat(gpu, window), 0);
    SDL_zero(nearest);
    nearest.address_mode_u = nearest.address_mode_v = nearest.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler = check(SDL_CreateGPUSampler(gpu, &nearest), "The graphics card can't draw this");
    vdp1_buffer = buffer(VRAM, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ);
    vdp2_buffer = buffer(VRAM, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ);
    rest_buffer = buffer(REST * 4, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ);
    SDL_zero(t);
    t.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    t.size = VRAM * 2 + REST * 4;
    upload = check(SDL_CreateGPUTransferBuffer(gpu, &t), "Not enough video memory");
    return 1;
}

static SDL_GPUTexture *picture(SDL_GPUTextureFormat format, int times)
{
    SDL_GPUTextureCreateInfo info;

    SDL_zero(info);
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = format;
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = (Uint32)(width * times);
    info.height = (Uint32)(height * times);
    info.layer_count_or_depth = info.num_levels = 1;
    return check(SDL_CreateGPUTexture(gpu, &info), "Not enough video memory");
}

static void set_size(int w, int h)
{
    int i, times = settings.sampling;

    while (times > 1 && (w * times > 16384 || h * times > 16384))
        times--;
    if (w < 1 || h < 1 || (w == width && h == height && times == sampling))
        return;
    width = w;
    height = h;
    sampling = times;
    for (i = 0; i < 3; i++) {
        SDL_ReleaseGPUTexture(gpu, targets[i]);
        targets[i] = picture(formats[i], times);
    }
    SDL_ReleaseGPUTexture(gpu, output);
    SDL_ReleaseGPUTexture(gpu, drawn);
    output = picture(output_format, 1);
    drawn = times > 1 ? picture(output_format, times) : NULL;
}

/* ---- the sprites and polygons ---- */

static Vertex *new_vertices(int n, int window_number, int shadow)
{
    Batch *b = batch_count ? &batches[batch_count - 1] : 0;

    if (vertex_count + n > vertex_room) {
        vertex_room = (vertex_count + n) * 2 + 4096;
        vertices = check(realloc(vertices, (size_t)vertex_room * sizeof *vertices), "Not enough memory");
    }
    if (!b || b->window != window_number || b->shadow != shadow) {
        if (batch_count == batch_room) {
            batch_room = batch_room * 2 + 64;
            batches = check(realloc(batches, (size_t)batch_room * sizeof *batches), "Not enough memory");
        }
        b = &batches[batch_count++];
        b->first = (Uint32)vertex_count;
        b->count = 0;
        b->window = window_number;
        b->shadow = shadow;
    }
    b->count += (Uint32)n;
    vertex_count += n;
    return &vertices[vertex_count - n];
}

static double volume(const Quad *q, int a, int b, int c)
{
    return q->x[a] * ((double)q->y[b] * q->w[c] - (double)q->w[b] * q->y[c]) -
           q->y[a] * ((double)q->x[b] * q->w[c] - (double)q->w[b] * q->x[c]) +
           q->w[a] * ((double)q->x[b] * q->y[c] - (double)q->y[b] * q->x[c]);
}

/* How the picture is spread over the quad: as if it were a square seen from somewhere. Where that can't be (three
 * corners, or a twisted one), each half is spread for itself. */
static void spread(const Quad *q, float by[4])
{
    double v[4], low, high;
    int i;

    v[0] = volume(q, 1, 2, 3);
    v[1] = volume(q, 0, 2, 3);
    v[2] = volume(q, 0, 1, 3);
    v[3] = volume(q, 0, 1, 2);
    low = high = v[0];
    for (i = 1; i < 4; i++) {
        low = v[i] < low ? v[i] : low;
        high = v[i] > high ? v[i] : high;
    }
    if (high < 0) {
        const double t = -low;
        low = -high;
        high = t;
    }
    for (i = 0; i < 4; i++)
        by[i] = low > 0 && high < low * 64 ? (float)(high / fabs(v[i])) : 1;
}

/* How many of VDP1's dots a picture has across: a stage's is wider */
static float across(void) { return (float)(screen_width + 2 * wide_extra()); }

static void add_quad(const Quad *q, int kind)
{
    static const int order[6] = { 0, 1, 2, 0, 2, 3 };
    static const float us[4] = { 0, 1, 1, 0 }, vs[4] = { 0, 0, 1, 1 };
    Vertex four[4], *to;
    float by[4];
    const float aside = (float)wide_extra() * (q->radar ? 1 + panels_out() : 1);
    int i, j;

    if (!(q->w[0] > 0) && !(q->w[1] > 0) && !(q->w[2] > 0) && !(q->w[3] > 0))
        return;
    spread(q, by);
    for (i = 0; i < 4; i++) {
        Vertex *v = &four[i];
        const u16 shade = q->mode & 4 ? r16u(0x05C00000u + q->gouraud * 8u + (u32)i * 2) : 0x4210;
        v->place[0] = (q->x[i] + aside * q->w[i]) * 2 / across() - q->w[i];
        v->place[1] = q->w[i] - q->y[i] * 2 / (float)screen_height;
        v->place[2] = q->w[i] - q->front;
        v->place[3] = q->w[i];
        v->texture[0] = (q->control & 16 ? 1 - us[i] : us[i]) * by[i];
        v->texture[1] = (q->control & 32 ? 1 - vs[i] : vs[i]) * by[i];
        v->texture[2] = by[i];
        for (j = 0; j < 3; j++)
            v->shade[j] = (float)((shade >> (j * 5) & 31) - 16) / 31;
        v->command[0] = (Uint32)q->picture << 16 | q->size;
        v->command[1] = (Uint32)q->mode << 16 | q->color;
        v->command[2] = (Uint32)kind;
        v->command[3] = 0;
    }
    to = new_vertices(6, q->window, (q->mode & 7) == 1);
    for (i = 0; i < 6; i++)
        to[i] = four[order[i]];
}

/* A line, as a quad one dot wide */
static void add_line(const Quad *q, int a, int b)
{
    Quad line = *q;
    float x0, y0, x1, y1, dx, dy, length;

    if (q->w[a] <= q->front || q->w[b] <= q->front)
        return;
    x0 = q->x[a] / q->w[a] + 0.5f;
    y0 = q->y[a] / q->w[a] + 0.5f;
    x1 = q->x[b] / q->w[b] + 0.5f;
    y1 = q->y[b] / q->w[b] + 0.5f;
    dx = x1 - x0;
    dy = y1 - y0;
    length = sqrtf(dx * dx + dy * dy);
    dx = length > 0 ? dx / length / 2 : 0.5f;
    dy = length > 0 ? dy / length / 2 : 0;
    line.x[0] = x0 - dx + dy; line.y[0] = y0 - dy - dx;
    line.x[1] = x1 + dx + dy; line.y[1] = y1 + dy - dx;
    line.x[2] = x1 + dx - dy; line.y[2] = y1 + dy + dx;
    line.x[3] = x0 - dx - dy; line.y[3] = y0 - dy + dx;
    line.w[0] = line.w[1] = line.w[2] = line.w[3] = 1;
    line.front = 0;
    add_quad(&line, 4);
}

static void make_vertices(void)
{
    int i;

    vertex_count = batch_count = 0;
    for (i = 0; i < quad_count; i++) {
        Quad half;
        const Quad *q = &quads[i];
        const int kind = q->control & 15;
        if (part < 1 && q->thing >= 0) {
            int j;
            half = *q;
            for (j = 0; j < 4; j++) {
                half.x[j] = q->before_x[j] + (q->x[j] - q->before_x[j]) * part;
                half.y[j] = q->before_y[j] + (q->y[j] - q->before_y[j]) * part;
                half.w[j] = q->before_w[j] + (q->w[j] - q->before_w[j]) * part;
            }
            q = &half;
        }
        if (kind == 5 || kind == 7) {
            add_line(q, 0, 1);
            add_line(q, 1, 2);
            add_line(q, 2, 3);
            add_line(q, 3, 0);
        } else if (kind == 6)
            add_line(q, 0, 1);
        else if (kind < 5)
            add_quad(q, kind);
    }
}

/* ---- the frame ---- */

/* The colors as 8 bits each, however the game keeps them; then the registers */
static void fill_rest(Uint32 *to)
{
    const int mode = r16u(REGISTERS + 0x0E) >> 12 & 3;
    u32 i;

    for (i = 0; i < 2048; i++) {
        u32 c;
        if (mode >= 2) {
            c = r32u(COLORS + (i & 1023) * 4);
            to[i] = (c & 0xFFFFFF) | c >> 31 << 24;
        } else {
            c = r16u(COLORS + (mode ? i : i & 1023) * 2);
            to[i] = (c & 31) * 255 / 31 | (c >> 5 & 31) * 255 / 31 << 8 | (c >> 10 & 31) * 255 / 31 << 16 | c >> 15 << 24;
        }
    }
    for (i = 0; i < 0x90; i++)
        to[2048 + i] = r16u(REGISTERS + i * 2);
}

static void send(SDL_GPUCopyPass *pass, SDL_GPUTransferBuffer *from, Uint32 offset, SDL_GPUBuffer *to, Uint32 size)
{
    SDL_GPUTransferBufferLocation a = { from, offset };
    SDL_GPUBufferRegion b = { to, 0, size };

    SDL_UploadToGPUBuffer(pass, &a, &b, true);
}

static void send_all(SDL_GPUCommandBuffer *commands)
{
    SDL_GPUTransferBuffer *more = NULL;
    SDL_GPUCopyPass *pass;
    const Uint32 size = (Uint32)vertex_count * sizeof(Vertex);

    if (fresh) {
        Uint8 *p = check(SDL_MapGPUTransferBuffer(gpu, upload, true), "Video memory can't be written");
        memcpy(p, at(0x05C00000u), VRAM);
        memcpy(p + VRAM, at(0x05E00000u), VRAM);
        fill_rest((Uint32 *)(void *)(p + VRAM * 2));
        SDL_UnmapGPUTransferBuffer(gpu, upload);
    }
    if (vertex_count) {
        SDL_GPUTransferBufferCreateInfo t;
        SDL_zero(t);
        t.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        t.size = size;
        more = check(SDL_CreateGPUTransferBuffer(gpu, &t), "Not enough video memory");
        memcpy(check(SDL_MapGPUTransferBuffer(gpu, more, false), "Video memory can't be written"), vertices, size);
        SDL_UnmapGPUTransferBuffer(gpu, more);
        if (vertex_count > buffer_room) {
            SDL_ReleaseGPUBuffer(gpu, vertex_buffer);
            buffer_room = vertex_count * 2;
            vertex_buffer = buffer((Uint32)buffer_room * sizeof(Vertex), SDL_GPU_BUFFERUSAGE_VERTEX);
        }
    }
    pass = SDL_BeginGPUCopyPass(commands);
    if (fresh) {
        send(pass, upload, 0, vdp1_buffer, VRAM);
        send(pass, upload, VRAM, vdp2_buffer, VRAM);
        send(pass, upload, VRAM * 2, rest_buffer, REST * 4);
    }
    if (more)
        send(pass, more, 0, vertex_buffer, size);
    SDL_EndGPUCopyPass(pass);
    SDL_ReleaseGPUTransferBuffer(gpu, more);
}

static SDL_Rect scissor_of(const Window *w)
{
    SDL_Rect r;
    const int wide = width * sampling, high = height * sampling;
    const float x = (float)wide / across(), y = (float)high / (float)screen_height, aside = (float)wide_extra();
    const int all = w->left <= 0 && w->right >= screen_width - 1;           /* then the sides belong to it too */
    const float left = all ? 0 : (float)w->left + aside, right = all ? across() : (float)(w->right + 1) + aside;

    r.x = SDL_clamp((int)lroundf(left * x), 0, wide);
    r.y = SDL_clamp((int)lroundf((float)w->top * y), 0, high);
    r.w = SDL_clamp((int)lroundf(right * x), r.x, wide) - r.x;
    r.h = SDL_clamp((int)lroundf((float)(w->bottom + 1) * y), r.y, high) - r.y;
    return r;
}

/* How many dots VDP2 shows */
static void vdp2_size(float *w, float *h)
{
    static const int across[4] = { 320, 352, 640, 704 }, down[4] = { 224, 240, 256, 256 };
    const int tvmd = r16u(REGISTERS);

    *w = (float)across[tvmd & 3];
    *h = (float)(down[tvmd >> 4 & 3] * ((tvmd >> 6 & 3) == 3 ? 2 : 1));
}

static void draw_all(SDL_GPUCommandBuffer *commands)
{
    struct { float size[4]; Uint32 options[4]; float sides[4]; Turning turning[2]; } frame;
    SDL_GPUBuffer *buffers[3];
    SDL_GPUColorTargetInfo to[3];
    SDL_GPUTextureSamplerBinding from[3];
    SDL_GPURenderPass *pass;
    int i;

    buffers[0] = vdp1_buffer;
    buffers[1] = vdp2_buffer;
    buffers[2] = rest_buffer;
    SDL_zeroa(to);
    SDL_zero(frame);
    frame.size[0] = across();
    frame.size[1] = (float)screen_height;
    frame.size[2] = (float)(width * sampling) / across();
    frame.size[3] = (float)(height * sampling) / (float)screen_height;
    frame.options[0] = (Uint32)settings.smooth_mesh;
    frame.options[1] = (Uint32)settings.smooth_textures;
    frame.sides[0] = (float)wide_extra();
    frame.sides[1] = panels_out();
    turning_screens(frame.turning, part);
    SDL_PushGPUFragmentUniformData(commands, 0, &frame, sizeof frame);
    for (i = 0; i < 3; i++) {
        to[i].texture = targets[i];
        to[i].load_op = SDL_GPU_LOADOP_CLEAR;
        to[i].store_op = SDL_GPU_STOREOP_STORE;
        to[i].cycle = true;
    }
    pass = SDL_BeginGPURenderPass(commands, to, 3, NULL);
    if (vertex_count) {
        SDL_GPUBufferBinding v = { vertex_buffer, 0 };
        int shadow = -1;
        SDL_BindGPUVertexBuffers(pass, 0, &v, 1);
        for (i = 0; i < batch_count; i++) {
            const SDL_Rect r = scissor_of(&windows[batches[i].window]);
            if (!r.w || !r.h)
                continue;
            if (shadow != batches[i].shadow) {
                shadow = batches[i].shadow;
                SDL_BindGPUGraphicsPipeline(pass, shadow ? shadow_pipeline : quad_pipeline);
                SDL_BindGPUFragmentStorageBuffers(pass, 0, buffers, 3);
            }
            SDL_SetGPUScissor(pass, &r);
            SDL_DrawGPUPrimitives(pass, batches[i].count, 1, batches[i].first, 0);
        }
    }
    SDL_EndGPURenderPass(pass);

    vdp2_size(&frame.size[0], &frame.size[1]);
    frame.size[0] += 2 * frame.sides[0];
    SDL_PushGPUFragmentUniformData(commands, 0, &frame, sizeof frame);
    to[0].texture = drawn ? drawn : output;
    pass = SDL_BeginGPURenderPass(commands, to, 1, NULL);
    SDL_BindGPUGraphicsPipeline(pass, screen_pipeline);
    for (i = 0; i < 3; i++) {
        from[i].texture = targets[i];
        from[i].sampler = sampler;
    }
    SDL_BindGPUFragmentSamplers(pass, 0, from, 3);
    SDL_BindGPUFragmentStorageBuffers(pass, 0, buffers, 3);
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
}

/* Many dots into one, and the menu over it */
static void finish(SDL_GPUCommandBuffer *commands)
{
    SDL_GPUColorTargetInfo to;
    SDL_GPUTextureSamplerBinding from = { drawn, sampler };
    SDL_GPURenderPass *pass;

    SDL_zero(to);
    to.texture = output;
    to.store_op = SDL_GPU_STOREOP_STORE;
    if (drawn) {
        const Sint32 times[4] = { sampling, 0, 0, 0 };
        to.load_op = SDL_GPU_LOADOP_DONT_CARE;
        SDL_PushGPUFragmentUniformData(commands, 0, times, sizeof times);
        pass = SDL_BeginGPURenderPass(commands, &to, 1, NULL);
        SDL_BindGPUGraphicsPipeline(pass, smaller_pipeline);
        SDL_BindGPUFragmentSamplers(pass, 0, &from, 1);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(pass);
    }
    if (menu_shown()) {
        const float w = (float)SDL_min(width, height * 4 / 3);
        const SDL_GPUViewport v = { ((float)width - w) / 2, 0, w, (float)height, 0, 1 };
        from.texture = menu_texture;
        to.load_op = SDL_GPU_LOADOP_LOAD;
        pass = SDL_BeginGPURenderPass(commands, &to, 1, NULL);
        SDL_BindGPUGraphicsPipeline(pass, menu_pipeline);
        SDL_SetGPUViewport(pass, &v);
        SDL_BindGPUFragmentSamplers(pass, 0, &from, 1);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(pass);
    }
}

static void send_menu(SDL_GPUCommandBuffer *commands)
{
    const SDL_Surface *s = menu_picture();
    SDL_GPUTransferBufferCreateInfo t;
    SDL_GPUTransferBuffer *b;
    SDL_GPUTextureTransferInfo from;
    SDL_GPUTextureRegion to;
    SDL_GPUCopyPass *pass;
    Uint8 *p;
    int y;

    if (!menu_texture) {
        SDL_GPUTextureCreateInfo info;
        SDL_zero(info);
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        info.width = (Uint32)s->w;
        info.height = (Uint32)s->h;
        info.layer_count_or_depth = info.num_levels = 1;
        menu_texture = check(SDL_CreateGPUTexture(gpu, &info), "Not enough video memory");
    }
    SDL_zero(t);
    SDL_zero(from);
    SDL_zero(to);
    t.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    t.size = (Uint32)(s->w * s->h * 4);
    b = check(SDL_CreateGPUTransferBuffer(gpu, &t), "Not enough video memory");
    p = check(SDL_MapGPUTransferBuffer(gpu, b, false), "Video memory can't be written");
    for (y = 0; y < s->h; y++)
        memcpy(p + y * s->w * 4, (const Uint8 *)s->pixels + y * s->pitch, (size_t)s->w * 4);
    SDL_UnmapGPUTransferBuffer(gpu, b);
    from.transfer_buffer = b;
    to.texture = menu_texture;
    to.w = (Uint32)s->w;
    to.h = (Uint32)s->h;
    to.d = 1;
    pass = SDL_BeginGPUCopyPass(commands);
    SDL_UploadToGPUTexture(pass, &from, &to, true);
    SDL_EndGPUCopyPass(pass);
    SDL_ReleaseGPUTransferBuffer(gpu, b);
}

/* A picture is 4:3, but a stage's may be as wide as the window, up to 64:27 */
float picture_shape(void)
{
    int w = alone_width, h = alone_height;

    if (window)
        SDL_GetWindowSizeInPixels(window, &w, &h);
    return settings.wide && h > 0 ? SDL_clamp((float)w / (float)h, 4.0f / 3, 64.0f / 27) : 4.0f / 3;
}

/* The largest picture in w by h */
static SDL_Rect picture_in(int w, int h)
{
    const float shape = across() / (float)screen_width * 4 / 3;
    SDL_Rect r;

    r.w = SDL_min(w, (int)lroundf((float)h * shape));
    r.h = SDL_min(h, (int)lroundf((float)w / shape));
    if (w - r.w < 6)                /* the dots beside it are whole ones: no thin black edge */
        r.w = w;
    r.x = (w - r.w) / 2;
    r.y = (h - r.h) / 2;
    return r;
}

void render_frame(float to_now)
{
    SDL_GPUCommandBuffer *commands = check(SDL_AcquireGPUCommandBuffer(gpu), "The graphics card doesn't answer");
    SDL_GPUTexture *screen = NULL;
    Uint32 w = 0, h = 0;
    SDL_Rect r;

    if (window && !SDL_WaitAndAcquireGPUSwapchainTexture(commands, window, &screen, &w, &h))
        fail("The window can't be drawn to: %s", SDL_GetError());
    if (window && !screen) {                /* it is minimized */
        SDL_SubmitGPUCommandBuffer(commands);
        return;
    }
    r = window ? picture_in((int)w, (int)h) : picture_in(alone_width, alone_height);
    set_size(r.w, r.h);
    part = motion_cut() ? 1 : to_now;
    make_vertices();
    send_all(commands);
    fresh = 0;
    if (menu_shown())
        send_menu(commands);
    draw_all(commands);
    finish(commands);
    if (screen) {
        SDL_GPUColorTargetInfo to;
        SDL_GPUTextureSamplerBinding from = { output, sampler };
        SDL_GPUViewport v = { (float)r.x, (float)r.y, (float)r.w, (float)r.h, 0, 1 };
        SDL_GPURenderPass *pass;
        SDL_zero(to);
        to.texture = screen;
        to.load_op = SDL_GPU_LOADOP_CLEAR;
        to.store_op = SDL_GPU_STOREOP_STORE;
        pass = SDL_BeginGPURenderPass(commands, &to, 1, NULL);
        SDL_BindGPUGraphicsPipeline(pass, copy_pipeline);
        SDL_SetGPUViewport(pass, &v);
        SDL_BindGPUFragmentSamplers(pass, 0, &from, 1);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(pass);
    }
    if (!SDL_SubmitGPUCommandBuffer(commands))
        fail("The graphics card stopped: %s", SDL_GetError());
}

/* The last picture as a .bmp */
int render_save(const char *path)
{
    SDL_GPUTransferBufferCreateInfo t;
    SDL_GPUTransferBuffer *b;
    SDL_GPUCommandBuffer *commands;
    SDL_GPUCopyPass *pass;
    SDL_GPUTextureRegion from;
    SDL_GPUTextureTransferInfo to;
    SDL_GPUFence *done;
    SDL_Surface *s;
    int ok = 0;

    if (!output)
        return 0;
    SDL_zero(t);
    SDL_zero(from);
    SDL_zero(to);
    t.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    t.size = (Uint32)(width * height * 4);
    b = check(SDL_CreateGPUTransferBuffer(gpu, &t), "Not enough video memory");
    from.texture = output;
    from.w = (Uint32)width;
    from.h = (Uint32)height;
    from.d = 1;
    to.transfer_buffer = b;
    commands = SDL_AcquireGPUCommandBuffer(gpu);
    pass = SDL_BeginGPUCopyPass(commands);
    SDL_DownloadFromGPUTexture(pass, &from, &to);
    SDL_EndGPUCopyPass(pass);
    done = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    SDL_WaitForGPUFences(gpu, true, &done, 1);
    SDL_ReleaseGPUFence(gpu, done);
    s = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_XBGR8888, SDL_MapGPUTransferBuffer(gpu, b, false), width * 4);
    if (s)
        ok = SDL_SaveBMP(s, path);
    SDL_DestroySurface(s);
    SDL_UnmapGPUTransferBuffer(gpu, b);
    SDL_ReleaseGPUTransferBuffer(gpu, b);
    return ok;
}

void render_end(void)
{
    if (!gpu)
        return;
    SDL_WaitForGPUIdle(gpu);
    if (window)
        SDL_ReleaseWindowFromGPUDevice(gpu, window);
    SDL_DestroyGPUDevice(gpu);
    gpu = NULL;
}

void render_new(void) { fresh = 1; }
