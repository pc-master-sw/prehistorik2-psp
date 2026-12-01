static void copy_title_art(const uint8_t *src)
{
    enum { SOURCE_W = 320, SOURCE_H = 200 };
    const int width = GAME_SCREEN_W, height = GAME_SCREEN_H;
    const int art_width = height * SOURCE_W / SOURCE_H;
    const int left = (width - art_width) / 2;
    uint16_t columns[width];
    for (int x = 0; x < width; ++x) {
        int column = x - left;
        /* Reflect the edges to fill the wider display without cropping the art. */
        if (column < 0) column = -1 - column;
        if (column >= art_width) column = 2 * art_width - 1 - column;
        columns[x] = (2 * column + 1) * SOURCE_W / (2 * art_width);
    }
    uint8_t *dst = g_res.vga;
    for (int y = 0; y < height; ++y) {
        const int row = (2 * y + 1) * SOURCE_H / (2 * height);
        const uint8_t *pixels = src + row * SOURCE_W;
        for (int x = 0; x < width; ++x) {
            dst[x] = pixels[columns[x]];
        }
        dst += width;
    }
    g_sys.copy_bitmap(g_res.vga, width, height);
}
