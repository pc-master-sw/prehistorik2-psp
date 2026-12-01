/* Texture pages presented to the GE must have power-of-two dimensions up to 512. */
enum { MAX_QUEUED_SPRITES = 256 };

struct packed_sprite {
    size_t offset;
    int width, height;
    int texture_width, texture_height;
};

struct sprite_set {
    uint8_t *pixels;
    struct packed_sprite *frames;
    int count;
};

struct sprite_vertex {
    int16_t u, v;
    int16_t x, y, z;
};

struct queued_sprite {
    const uint8_t *pixels;
    int width, height;
    int x, y, image_width, image_height;
    bool flip;
};

static struct sprite_set sprite_sets[RENDER_SPR_COUNT];
static struct queued_sprite queued_sprites[MAX_QUEUED_SPRITES];
static unsigned queued_count;
static _Alignas(16) uint32_t sprite_palette[256];
static struct sys_rect_t sprite_clip;

static void render_set_sprites_clipping_rect(int x, int y, int w, int h)
{
    const int left = x > 0 ? x : 0;
    const int top = y > 0 ? y : 0;
    const int right = x + w < SCREEN_W ? x + w : SCREEN_W;
    const int bottom = y + h < SCREEN_H ? y + h : SCREEN_H;
    sprite_clip = (struct sys_rect_t){left, top, right - left, bottom - top};
}

static bool clip_sprite(const struct queued_sprite *sprite, struct sprite_vertex out[2])
{
    const struct sys_rect_t *clip = zoom_frame ? &zoom_source : &sprite_clip;
    const int xmax = sprite->x + sprite->image_width;
    const int ymax = sprite->y + sprite->image_height;
    const int clip_xmax = clip->x + clip->w;
    const int clip_ymax = clip->y + clip->h;
    const int x0 = sprite->x > clip->x ? sprite->x : clip->x;
    const int y0 = sprite->y > clip->y ? sprite->y : clip->y;
    const int x1 = xmax < clip_xmax ? xmax : clip_xmax;
    const int y1 = ymax < clip_ymax ? ymax : clip_ymax;
    if (x0 >= x1 || y0 >= y1) return false;

    const int u0 = sprite->flip ? xmax - x0 : x0 - sprite->x;
    const int u1 = sprite->flip ? xmax - x1 : x1 - sprite->x;
    out[0] = (struct sprite_vertex){u0, y0 - sprite->y, x0, y0, 0};
    out[1] = (struct sprite_vertex){u1, y1 - sprite->y, x1, y1, 0};
    if (zoom_frame) {
        for (int i = 0; i < 2; ++i) {
            out[i].x = ZOOM_LEFT + ((out[i].x - clip->x) * ZOOM_W + DOS_W / 2) / DOS_W;
            out[i].y = ((out[i].y - clip->y) * SCREEN_H + DOS_H / 2) / DOS_H;
        }
    }
    return true;
}

static int texture_size(int extent, int minimum)
{
    int size = minimum;
    while (size < extent) size *= 2;
    return size;
}

static void render_unload_sprites(int type)
{
    struct sprite_set *set = &sprite_sets[type];
    free(set->frames);
    free(set->pixels);
    *set = (struct sprite_set){0};
    queued_count = 0;
}

static void render_load_sprites(int type, int count, const struct sys_rect_t *rects,
                                const uint8_t *pixels, int width, int height,
                                uint8_t color_key, bool update_palette)
{
    (void)update_palette;
    struct sprite_set *set = &sprite_sets[type];
    render_unload_sprites(type);
    struct packed_sprite *frames = calloc((size_t)count, sizeof(*frames));
    if (!frames) return;

    size_t total = 0;
    for (int i = 0; i < count; ++i) {
        const struct sys_rect_t r = rects[i];
        if (r.w <= 0 || r.h <= 0 || r.w > 512 || r.h > 512 ||
            r.x < 0 || r.y < 0 || r.x > width - r.w || r.y > height - r.h)
            continue;
        int tw = texture_size(r.w, 16), th = texture_size(r.h, 1);
        frames[i] = (struct packed_sprite){total, r.w, r.h, tw, th};
        total += (size_t)tw * th;
    }
    uint8_t *packed = total ? memalign(16, total) : NULL;
    if (!packed) {
        free(frames);
        return;
    }
    memset(packed, color_key, total);
    for (int i = 0; i < count; ++i) {
        const struct packed_sprite frame = frames[i];
        if (!frame.width) continue;
        for (int y = 0; y < frame.height; ++y) {
            const uint8_t *row = pixels + (size_t)(rects[i].y + y) * width + rects[i].x;
            memcpy(packed + frame.offset + (size_t)y * frame.texture_width, row, (size_t)frame.width);
        }
    }
    sceKernelDcacheWritebackRange(packed, total);
    *set = (struct sprite_set){packed, frames, count};
}

static void render_add_sprite(int type, int frame, int x, int y, int flip)
{
    const struct sprite_set *set = &sprite_sets[type];
    if (frame < 0 || frame >= set->count || queued_count == MAX_QUEUED_SPRITES) return;
    const struct packed_sprite *image = &set->frames[frame];
    if (!image->width) return;
    queued_sprites[queued_count++] = (struct queued_sprite){
        .pixels = set->pixels + image->offset,
        .width = image->texture_width,
        .height = image->texture_height,
        .x = x,
        .y = y,
        .image_width = image->width,
        .image_height = image->height,
        .flip = flip != 0,
    };
}

static void render_clear_sprites(void)
{
    queued_count = 0;
}

static void draw_sprites(void)
{
    if (!queued_count) return;
    memcpy(sprite_palette, _clut, sizeof sprite_palette);
    /* All of the Prehistorik 2 sprite sets use index zero as their color key. */
    sprite_palette[0] &= 0x00ffffff;
    sceKernelDcacheWritebackRange(sprite_palette, sizeof sprite_palette);
    sceGuClutMode(GU_PSM_8888, 0, 0xff, 0);
    sceGuClutLoad(32, sprite_palette);
    sceGuTexMode(GU_PSM_T8, 0, 0, 0);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuAlphaFunc(GU_GREATER, 0, 0xff);
    sceGuEnable(GU_ALPHA_TEST);
    const uint8_t *previous = NULL;
    for (unsigned i = 0; i < queued_count; ++i) {
        const struct queued_sprite *sprite = &queued_sprites[i];
        struct sprite_vertex corners[2];
        if (!clip_sprite(sprite, corners)) continue;
        if (sprite->pixels != previous) {
            sceGuTexImage(0, sprite->width, sprite->height, sprite->width, sprite->pixels);
            previous = sprite->pixels;
        }
        void *vertices = sceGuGetMemory(sizeof corners);
        memcpy(vertices, corners, sizeof corners);
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, NULL, vertices);
    }
    sceGuDisable(GU_ALPHA_TEST);
}
