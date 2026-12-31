/* Host tests for title-background.h in a temporary directory. Pictures given
 * as arguments must decode; their pixels are written next to them as .bgra. */
#include <assert.h>
#include <math.h>
#include "title-background.h"

static uint32_t out[TITLE_BACKGROUND_WIDTH * TITLE_BACKGROUND_HEIGHT];

static void put(const char *path, const void *data, size_t size)
{
    assert(!forever_write_file(path, data, size));
}

int main(int argc, char **argv)
{
    char dir[] = "/tmp/title-background-XXXXXX", png[64], jpg[64], pixels[64], source[64];
    uint8_t *rgb = malloc(512 * 512 * 3), *data, half[4 * 2 * 4];
    size_t size;
    struct stat st;

    assert(rgb && mkdtemp(dir));
    snprintf(png, sizeof(png), "%s/background.png", dir);
    snprintf(jpg, sizeof(jpg), "%s/background.jpg", dir);
    snprintf(pixels, sizeof(pixels), "%s/pixels", dir);
    snprintf(source, sizeof(source), "%s/source", dir);
    const char *const pictures[] = {png, jpg};

    /* 4x2: cropped left and right to 16:9, so the outer columns weigh little */
    for (int i = 0; i < 8; ++i)
    {
        const uint8_t c[4] = {i % 4 < 2 ? 255 : 0, 0, i % 4 < 2 ? 0 : 255, 255};
        memcpy(half + i * 4, c, 4);
    }
    title_background_scale(half, 4, 2, out);
    assert(out[0] == 0xffff0000u && out[TITLE_BACKGROUND_WIDTH - 1] == 0xff0000ffu); /* red left, blue right */
    assert(out[TITLE_BACKGROUND_WIDTH * TITLE_BACKGROUND_HEIGHT - 1] == 0xff0000ffu);

    assert(title_background_update(pictures, 2, pixels, source) == -ENOENT);
    for (int i = 0; i < 512 * 512; ++i) { rgb[i * 3] = 10; rgb[i * 3 + 1] = 20; rgb[i * 3 + 2] = 30; }
    assert((data = title_icon_png(rgb, &size)));
    put(jpg, data, size);
    assert(title_background_update(pictures, 2, pixels, source) == 1);
    assert(title_background_update(pictures, 2, pixels, source) == 0); /* unchanged: not made again */
    assert(!stat(pixels, &st) && (size_t)st.st_size == TITLE_BACKGROUND_BYTES);
    free(data);
    assert((data = title_icon_read(pixels, TITLE_BACKGROUND_BYTES, &size)));
    assert(!memcmp(data, "\x1e\x14\x0a\xff", 4)); /* B, G, R, A */
    free(data);

    /* background.png goes first; a broken one leaves the last pixels */
    put(png, "not a picture", 13);
    assert(title_background_update(pictures, 2, pixels, source) == -EINVAL);
    assert(!stat(pixels, &st) && (size_t)st.st_size == TITLE_BACKGROUND_BYTES);
    unlink(png);
    assert(title_background_update(pictures, 2, pixels, source) == 0);
    unlink(jpg);
    assert(title_background_update(pictures, 2, pixels, source) == -ENOENT);
    assert(stat(pixels, &st)); /* back to the app's own picture */
    assert(!rmdir(dir));
    free(rgb);

    for (int i = 1; i < argc; ++i)
    {
        char made[4096], record[4096];
        snprintf(made, sizeof(made), "%s.bgra", argv[i]);
        snprintf(record, sizeof(record), "%s.source", argv[i]);
        int result = title_background_make(argv[i], made, record);
        printf("%s: %d\n", argv[i], result);
        assert(result == 1);
        unlink(record);
    }
    puts("title background: PASS");
    return 0;
}
