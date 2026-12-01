enum {
    DOS_W = 320,
    DOS_H = 200,
    DOS_HUD_H = 24,
    DOS_WORLD_H = DOS_H - DOS_HUD_H,
    ZOOM_W = DOS_W * SCREEN_H / DOS_H,
    ZOOM_LEFT = (SCREEN_W - ZOOM_W) / 2
};

static bool dos_zoom;
static bool zoom_frame;
static struct sys_rect_t zoom_source;

static void psp_copy_bitmap(const uint8_t *pixels, int w, int h);

void psp_copy_gameplay_bitmap(const uint8_t *pixels, int player_x, int player_y)
{
    if (!dos_zoom) {
        psp_copy_bitmap(pixels, SCREEN_W, SCREEN_H);
        return;
    }
    zoom_frame = true;
    /* The crop follows the player within the already rendered playfield. */
    int x = player_x - DOS_W / 2;
    int y = player_y - 120;
    if (x < 0) x = 0;
    if (x > SCREEN_W - DOS_W) x = SCREEN_W - DOS_W;
    if (y < 0) y = 0;
    if (y > SCREEN_H - DOS_H) y = SCREEN_H - DOS_H;
    zoom_source = (struct sys_rect_t){x, y, DOS_W, DOS_WORLD_H};

    uint16_t columns[ZOOM_W];
    for (int i = 0; i < ZOOM_W; ++i) {
        columns[i] = (2 * i + 1) * DOS_W / (2 * ZOOM_W);
    }
    uint32_t *dst = (uint32_t *)((uint8_t *)sceGeEdramGetAddr() + _fb_offset);
    const int right = ZOOM_LEFT + ZOOM_W;
    for (int row = 0; row < SCREEN_H; ++row) {
        const int sy = (2 * row + 1) * DOS_H / (2 * SCREEN_H);
        const uint8_t *source = sy < DOS_WORLD_H
            ? pixels + (y + sy) * SCREEN_W + x
            : pixels + (SCREEN_H - DOS_H + sy) * SCREEN_W + (SCREEN_W - DOS_W) / 2;
        memset(dst, 0, ZOOM_LEFT * sizeof(*dst));
        for (int col = 0; col < ZOOM_W; ++col) {
            dst[ZOOM_LEFT + col] = _clut[source[columns[col]]];
        }
        memset(dst + right, 0, (SCREEN_W - right) * sizeof(*dst));
        dst += SCREEN_PITCH;
    }
}
