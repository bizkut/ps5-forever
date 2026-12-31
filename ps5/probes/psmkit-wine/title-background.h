/* The picture behind Battle.net: the user's own background.png or
 * background.jpg in the user data folder. It is scaled to fill the display and
 * kept as raw pixels for the compositor, which falls back to the app's own
 * picture. */
#ifndef TITLE_BACKGROUND_H
#define TITLE_BACKGROUND_H

#include "title-icon.h" /* stb_image and the file helpers */

#define TITLE_BACKGROUND_WIDTH 1920
#define TITLE_BACKGROUND_HEIGHT 1080
#define TITLE_BACKGROUND_BYTES ((size_t)TITLE_BACKGROUND_WIDTH * TITLE_BACKGROUND_HEIGHT * 4)
#define TITLE_BACKGROUND_MAX_FILE (32u * 1024u * 1024u)
#define TITLE_BACKGROUND_MAX_SIDE 8192

/* Scale w x h RGBA to cover the display, cropping what sticks out equally on
 * both sides: 0xAARRGGBB words, bilinear, averaged over the source pixels each
 * output pixel covers when shrinking. */
static inline void title_background_scale(const uint8_t *rgba, int w, int h, uint32_t *out)
{
    double step = (double)w / TITLE_BACKGROUND_WIDTH, other = (double)h / TITLE_BACKGROUND_HEIGHT;
    double left, top;
    int samples;

    if (other < step) step = other;
    left = (w - step * TITLE_BACKGROUND_WIDTH) / 2;
    top = (h - step * TITLE_BACKGROUND_HEIGHT) / 2;
    samples = step > 1 ? (int)step + 1 : 1;
    for (int y = 0; y < TITLE_BACKGROUND_HEIGHT; ++y)
        for (int x = 0; x < TITLE_BACKGROUND_WIDTH; ++x)
        {
            double sum[3] = {0};
            for (int sy = 0; sy < samples; ++sy)
                for (int sx = 0; sx < samples; ++sx)
                {
                    double px = left + (x + (sx + 0.5) / samples) * step - 0.5;
                    double py = top + (y + (sy + 0.5) / samples) * step - 0.5;
                    int x0, y0, x1, y1;
                    if (px < 0) px = 0;
                    if (py < 0) py = 0;
                    if (px > w - 1) px = w - 1;
                    if (py > h - 1) py = h - 1;
                    x0 = (int)px; y0 = (int)py;
                    x1 = x0 + 1 < w ? x0 + 1 : x0; y1 = y0 + 1 < h ? y0 + 1 : y0;
                    px -= x0; py -= y0;
                    for (int c = 0; c < 3; ++c)
                        sum[c] += (rgba[((size_t)y0 * w + x0) * 4 + c] * (1 - px) +
                                   rgba[((size_t)y0 * w + x1) * 4 + c] * px) * (1 - py) +
                                  (rgba[((size_t)y1 * w + x0) * 4 + c] * (1 - px) +
                                   rgba[((size_t)y1 * w + x1) * 4 + c] * px) * py;
                }
            for (int c = 0; c < 3; ++c) sum[c] = sum[c] / (samples * samples) + 0.5;
            out[(size_t)y * TITLE_BACKGROUND_WIDTH + x] =
                0xff000000u | (uint32_t)sum[0] << 16 | (uint32_t)sum[1] << 8 | (uint32_t)sum[2];
        }
}

/* Make pixels from picture unless source already records this picture (its
 * path, size and time). 1 written, 0 current, -errno failure; a picture that
 * does not decode leaves the old pixels alone. */
static inline int title_background_make(const char *picture, const char *pixels, const char *source)
{
    struct stat st, made;
    char record[320], recorded[320];
    uint8_t *data, *rgba;
    uint32_t *out;
    size_t size = 0;
    int width, height, components, error;

    if (stat(picture, &st)) return -errno;
    if (snprintf(record, sizeof(record), "%s %lld %lld\n", picture, (long long)st.st_size,
                 (long long)st.st_mtime) >= (int)sizeof(record)) return -ENAMETOOLONG;
    if (!stat(pixels, &made) && (size_t)made.st_size == TITLE_BACKGROUND_BYTES &&
        forever_read_file(source, recorded, sizeof(recorded)) >= 0 && !strcmp(record, recorded))
        return 0;
    if (!(data = title_icon_read(picture, TITLE_BACKGROUND_MAX_FILE, &size))) return -errno;
    if (!stbi_info_from_memory(data, (int)size, &width, &height, &components) ||
        width <= 0 || height <= 0 || width > TITLE_BACKGROUND_MAX_SIDE || height > TITLE_BACKGROUND_MAX_SIDE)
    {
        free(data);
        return -EINVAL;
    }
    rgba = stbi_load_from_memory(data, (int)size, &width, &height, &components, 4);
    free(data);
    if (!rgba) return -EINVAL;
    if (!(out = malloc(TITLE_BACKGROUND_BYTES)))
    {
        stbi_image_free(rgba);
        return -ENOMEM;
    }
    title_background_scale(rgba, width, height, out);
    stbi_image_free(rgba);
    error = forever_write_file(pixels, out, TITLE_BACKGROUND_BYTES);
    free(out);
    if (error) return error;
    return (error = forever_write_file(source, record, strlen(record))) ? error : 1;
}

/* The first of the pictures that exists decides. Without one the pixels go, so
 * the app's own picture is back. As title_background_make, or -ENOENT. */
static inline int title_background_update(const char *const *pictures, unsigned count,
                                          const char *pixels, const char *source)
{
    for (unsigned i = 0; i < count; ++i)
        if (forever_exists(pictures[i])) return title_background_make(pictures[i], pixels, source);
    unlink(pixels);
    unlink(source);
    return -ENOENT;
}

#endif
