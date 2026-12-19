#include "voice-state.h"
#include "input.h"
#include "../probes/psmkit-wine/forever-menu-settings.h"
#include <string.h>

struct voice_hold_result voice_hold_update(struct voice_hold *hold, int down, int connected,
    unsigned touches, unsigned touch_id, int x, int y, uint64_t now, int enabled)
{
    struct voice_hold_result out = {0};
    if (!connected) down = 0;
    if (hold->phase == VOICE_IDLE && down)
    {
        hold->phase = enabled && touches < 2 ? VOICE_DEFERRED : VOICE_PASSTHROUGH;
        hold->pressed_us = now;
        hold->x = x; hold->y = y;
        hold->touches = touches;
        hold->touch_id = touch_id;
        hold->max_move_squared = 0;
        hold->enabled = !!enabled;
        if (hold->phase == VOICE_DEFERRED) out.actions |= VOICE_CAPTURE;
    }
    if (down)
    {
        if (touches != hold->touches || touch_id != hold->touch_id)
        {
            /* Contact replacement or a transient count change is not motion.
             * Keep the earlier maximum, but start this contact at its origin. */
            hold->x = x; hold->y = y;
            hold->touches = touches;
            hold->touch_id = touch_id;
        }
        else if (touches)
        {
            int64_t dx = (int64_t)x - hold->x, dy = (int64_t)y - hold->y;
            uint64_t squared = (uint64_t)(dx * dx + dy * dy);
            if (squared > hold->max_move_squared) hold->max_move_squared = squared;
        }
    }
    if (hold->phase == VOICE_DEFERRED)
    {
        if (down && now - hold->pressed_us < VOICE_HOLD_US &&
            hold->max_move_squared > VOICE_MOVE_UNITS * VOICE_MOVE_UNITS)
        {
            hold->phase = VOICE_DRAG;
            out.actions |= VOICE_DISCARD;
        }
        else if (connected && now - hold->pressed_us >= VOICE_HOLD_US)
        {
            hold->phase = VOICE_RECORDING;
            out.actions |= VOICE_START;
        }
    }
    out.suppress_touch = hold->phase == VOICE_DEFERRED || hold->phase == VOICE_RECORDING;
    out.suppress_motion = out.suppress_touch;
    if (!down && hold->phase != VOICE_IDLE)
    {
        out.ended = hold->phase;
        if (hold->phase == VOICE_DEFERRED)
        {
            out.actions |= VOICE_DISCARD;
            if (connected) out.actions |= VOICE_CLICK;
        }
        if (hold->phase == VOICE_RECORDING)
        {
            out.actions |= connected ? VOICE_FINISH : VOICE_DISCARD;
        }
        hold->phase = VOICE_IDLE;
    }
    return out;
}

unsigned voice_hold_max_move(const struct voice_hold *hold)
{
    uint64_t remainder = hold->max_move_squared, root = 0, bit = UINT64_C(1) << 62;
    while (bit > remainder) bit >>= 2;
    while (bit)
    {
        if (remainder >= root + bit) { remainder -= root + bit; root = (root >> 1) + bit; }
        else root >>= 1;
        bit >>= 2;
    }
    return (unsigned)(root + !!remainder);
}

int voice_setting_enabled(const char *text)
{
    size_t begin = 0, end = 0;
    if (!text || forever_menu_switch_span(text, strlen(text), "voice", &begin, &end) != 1) return 0;
    return end - begin == 2 && !memcmp(text + begin, "on", 2);
}

enum voice_language voice_setting_language(const char *text)
{
    size_t begin = 0, end = 0;
    if (!text || forever_menu_switch_span(text, strlen(text), "voice_language", &begin, &end) != 1)
        return VOICE_LANGUAGE_AUTO;
    return end - begin == 2 && !memcmp(text + begin, "en", 2) ? VOICE_LANGUAGE_ENGLISH : VOICE_LANGUAGE_AUTO;
}

unsigned voice_audio_ctx(size_t samples)
{
    /* large-v3-turbo loops or emits dots below a 10-s window (512 frames);
     * previews pay a third of a full window instead of all of it. */
    size_t frames = samples / 320 + !!(samples % 320);
    if (frames < 512) frames = 512;
    return frames > 1472 ? 1500 : (unsigned)((frames + 63) / 64 * 64);
}
unsigned voice_max_tokens(size_t samples)
{
    /* Dense scripts use several tokens a syllable: a tight cap cut words and
     * left half a character behind. Runaway loops are still bounded. */
    size_t seconds = samples / 16000 + !!(samples % 16000);
    return seconds >= 21 ? 224 : (unsigned)(16 + 10 * seconds);
}
int voice_pcm_nonzero(const int16_t *samples, size_t count)
{
    for (size_t i = 0; i < count; i++) if (samples[i]) return 1;
    return 0;
}

/* Powers are mean squares of [-1, 1] samples: 1e-6 is -60 dBFS RMS. The
 * title imports no libm for this path, so levels stay linear. */
#define VOICE_FLOOR_POWER 1e-6f
#define VOICE_MIN_SPEECH_POWER 1.6e-6f /* -58 dBFS sustained */
#define VOICE_TARGET_POWER 0.01f      /* -20 dBFS speech RMS */
#define VOICE_MAX_GAIN 31.6f          /* +30 dB */
#define VOICE_LEAD_SAMPLES 4800u      /* 300 ms kept before the first voiced frame */
#define VOICE_TAIL_SAMPLES 6400u      /* 400 ms after the last one */
#define VOICE_BINS 112u

static float voice_sqrt(float x)
{
    uint32_t bits;
    float root;
    if (!(x > 0)) return 0;
    memcpy(&bits, &x, sizeof(bits));
    bits = (bits >> 1) + 0x1fc00000u;
    memcpy(&root, &bits, sizeof(root));
    for (unsigned i = 0; i < 4; i++) root = 0.5f * (root + x / root);
    return root;
}
/* Half-octave power bins (1.5 dB) from the float exponent, for a percentile. */
static unsigned voice_bin(float power)
{
    uint32_t bits;
    int exponent;
    if (!(power > 0)) return 0;
    memcpy(&bits, &power, sizeof(bits));
    exponent = (int)((bits >> 23) & 0xff) - 127 + 54;
    if (exponent < 0) return 0;
    unsigned bin = (unsigned)exponent * 2 + ((bits >> 22) & 1);
    return bin < VOICE_BINS ? bin : VOICE_BINS - 1;
}
static float voice_bin_power(unsigned bin)
{
    uint32_t bits = (uint32_t)((int)(bin / 2) - 54 + 127) << 23 | (uint32_t)(bin & 1) << 22;
    float power;
    memcpy(&power, &bits, sizeof(power));
    return power;
}
static float voice_sustained(const float *frames, size_t n, size_t i)
{
    float power = frames[i];
    if (i && frames[i - 1] < power) power = frames[i - 1];
    if (i + 1 < n && frames[i + 1] < power) power = frames[i + 1];
    return power;
}

struct voice_span voice_condition(float *pcm, size_t count, float *frames, size_t frame_capacity)
{
    struct voice_span span = {0, count, 1.0f, 0};
    unsigned histogram[VOICE_BINS] = {0};
    if (!pcm || !count || !frames || !frame_capacity) return span;
    /* 80 Hz one-pole high-pass: DC offset and handling rumble carry no speech. */
    float last_in = pcm[0], last_out = 0;
    for (size_t i = 0; i < count; i++)
    {
        float x = pcm[i];
        last_out = 0.9695f * (last_out + x - last_in);
        last_in = x;
        pcm[i] = last_out;
    }
    size_t width = VOICE_FRAME_SAMPLES;
    if ((count + width - 1) / width > frame_capacity)
        width = (count + frame_capacity - 1) / frame_capacity;
    size_t n = (count + width - 1) / width;
    for (size_t f = 0; f < n; f++)
    {
        size_t at = f * width, length = count - at < width ? count - at : width;
        float sum = 0;
        for (size_t i = 0; i < length; i++) sum += pcm[at + i] * pcm[at + i];
        frames[f] = sum / (float)length;
        histogram[voice_bin(frames[f])]++;
    }
    /* Sustained level ignores one-frame clicks, such as pressing the sticks. */
    float loud = 0;
    for (size_t f = 0; f < n; f++)
    {
        float power = voice_sustained(frames, n, f);
        if (power > loud) loud = power;
    }
    size_t seen = 0, rank = n / 10;
    unsigned bin = 0;
    for (; bin + 1 < VOICE_BINS; bin++)
        if ((seen += histogram[bin]) > rank) break;
    float noise = voice_bin_power(bin);
    /* Silence and steady hiss: Whisper invents captions such as "Thank you." */
    if (loud < VOICE_MIN_SPEECH_POWER || loud < 2.5f * noise) return span;
    float threshold = noise * 7.94f; /* +9 dB over the floor */
    if (threshold > loud * 0.0158f) threshold = loud * 0.0158f; /* never above loud - 18 dB */
    if (threshold < VOICE_FLOOR_POWER) threshold = VOICE_FLOOR_POWER;
    size_t first = n, last = 0, voiced = 0;
    float voiced_power = 0;
    for (size_t f = 0; f < n; f++)
    {
        if (voice_sustained(frames, n, f) <= threshold) continue;
        if (first == n) first = f;
        last = f;
    }
    if (first == n) return span;
    for (size_t f = first; f <= last; f++)
        if (frames[f] > threshold) { voiced_power += frames[f]; voiced++; }
    /* Sustained frames reach one frame past each side of their run. */
    if (first) first--;
    if (last + 1 < n) last++;
    span.begin = first * width > VOICE_LEAD_SAMPLES ? first * width - VOICE_LEAD_SAMPLES : 0;
    span.end = (last + 1) * width + VOICE_TAIL_SAMPLES;
    if (span.end > count) span.end = count;
    float gain = voiced ? voice_sqrt(VOICE_TARGET_POWER * (float)voiced / voiced_power) : 1.0f;
    if (gain < 1.0f) gain = 1.0f;
    if (gain > VOICE_MAX_GAIN) gain = VOICE_MAX_GAIN;
    for (size_t i = span.begin; i < span.end; i++)
    {
        float x = pcm[i] * gain, magnitude = x < 0 ? -x : x;
        /* Soft knee above 0.8 keeps boosted peaks below full scale. */
        if (magnitude > 0.8f)
        {
            float over = (magnitude - 0.8f) / 0.2f;
            magnitude = 0.8f + 0.2f * over / (1.0f + over);
            x = x < 0 ? -magnitude : magnitude;
        }
        pcm[i] = x;
    }
    span.gain = gain;
    span.speech = 1;
    return span;
}

/* One scalar; 0xffffffff for invalid or truncated input, consuming one byte. */
static unsigned voice_utf8_next(const unsigned char *s, size_t remaining, uint32_t *cp)
{
    unsigned want = *s < 0x80 ? 1 : *s >= 0xc2 && *s <= 0xdf ? 2 :
        *s >= 0xe0 && *s <= 0xef ? 3 : *s >= 0xf0 && *s <= 0xf4 ? 4 : 0;
    *cp = 0xffffffffu;
    if (!want || remaining < want) return 1;
    if (want == 1) { *cp = *s; return 1; }
    uint32_t value = *s & (0x7f >> want);
    for (unsigned i = 1; i < want; i++)
    {
        if ((s[i] & 0xc0) != 0x80) return 1;
        value = value * 64 + (s[i] & 63);
    }
    if (value < (want == 2 ? 0x80u : want == 3 ? 0x800u : 0x10000u) || value > 0x10ffff ||
        (value >= 0xd800 && value <= 0xdfff)) return 1;
    *cp = value;
    return want;
}
static size_t voice_utf8_put(char *out, uint32_t cp)
{
    unsigned bytes = cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
    for (unsigned n = bytes; n > 1; n--) { out[n - 1] = (char)(0x80 | (cp & 63)); cp >>= 6; }
    out[0] = (char)(bytes == 1 ? cp : (0xf0u << (4 - bytes)) | cp);
    return bytes;
}
static int voice_caption_open(uint32_t cp)
{
    return cp == '[' || cp == '(' || cp == 0xff08 || cp == 0xff3b || cp == 0x3010;
}
static int voice_caption_close(uint32_t cp)
{
    return cp == ']' || cp == ')' || cp == 0xff09 || cp == 0xff3d || cp == 0x3011;
}

void voice_clean_text(char *text, int latin)
{
    const unsigned char *in = (const unsigned char *)text;
    size_t remaining = strlen(text), used = 0;
    unsigned depth = 0;
    int pending_space = 0;
    while (remaining)
    {
        uint32_t cp;
        unsigned n = voice_utf8_next(in, remaining, &cp);
        in += n; remaining -= n;
        if (cp == 0xffffffffu) continue;
        if (voice_caption_open(cp)) { depth++; continue; }
        if (depth) { if (voice_caption_close(cp)) depth--; continue; }
        if (voice_caption_close(cp)) continue;
        /* Typographic marks become ASCII the game font is sure to have. */
        if (cp == 0x2018 || cp == 0x2019 || cp == 0x201a || cp == 0x2032) cp = '\'';
        else if (cp == 0x201c || cp == 0x201d || cp == 0x201e) cp = '"';
        else if (cp >= 0x2010 && cp <= 0x2015) cp = '-';
        if (cp == ' ' || cp == '\t' || cp == '\n' || cp == '\r' || cp == 0xa0 || cp == 0x3000)
        {
            pending_space = used != 0;
            continue;
        }
        if (cp < 0x20 || (cp >= 0x7f && cp < 0xa0) || cp == 0xfffd || cp == 0xfeff ||
            (cp >= 0x200b && cp <= 0x200f) || (cp >= 0x2060 && cp <= 0x206f) ||
            (cp >= 0x2669 && cp <= 0x266f) || (cp >= 0xe000 && cp <= 0xf8ff) ||
            (cp & 0xfffe) == 0xfffe || (cp >= 0xfdd0 && cp <= 0xfdef)) continue;
        if (latin && cp >= 0x250 && cp != 0x2026 && cp != 0x20ac) continue;
        /* A dropped caption must not leave "word ," behind. */
        if (pending_space && !(cp == '.' || cp == ',' || cp == '!' || cp == '?' || cp == ';' ||
                               cp == ':' || cp == 0x2026)) text[used++] = ' ';
        pending_space = 0;
        if (cp == 0x2026) { memcpy(text + used, "...", 3); used += 3; }
        else used += voice_utf8_put(text + used, cp);
    }
    text[used] = 0;
}

size_t voice_prompt(enum voice_language language, const char *words, char *out, size_t size)
{
    static const char english[] = "LFG for the raid? Need a tank and a healer, then we pull. gg, brb.";
    size_t used = 0, entries = 0;
    if (!out || !size) return 0;
    out[0] = 0;
    if (language == VOICE_LANGUAGE_ENGLISH && sizeof(english) <= size)
    {
        memcpy(out, english, sizeof(english));
        used = sizeof(english) - 1;
    }
    for (const char *at = words; at && *at;)
    {
        while (*at == ' ' || *at == '\t') at++;
        if (*at == '#') { while (*at && *at != '\n') at++; continue; }
        const char *begin = at;
        while (*at && *at != '\n' && *at != '\r' && *at != ',' && *at != ';') at++;
        const char *end = at;
        if (*at) at++;
        while (end > begin && (end[-1] == ' ' || end[-1] == '\t')) end--;
        size_t length = (size_t)(end - begin);
        int control = 0;
        for (size_t i = 0; i < length; i++) control |= (unsigned char)begin[i] < 0x20;
        if (!length || control) continue;
        /* used, ", " or " ", the entry, then the closing "." and NUL. */
        size_t need = used + (entries ? 2 : used ? 1 : 0) + length + 2;
        if (need > size) break;
        if (entries) { memcpy(out + used, ", ", 2); used += 2; }
        else if (used) out[used++] = ' ';
        memcpy(out + used, begin, length);
        used += length;
        entries++;
    }
    if (entries) out[used++] = '.';
    out[used] = 0;
    return used;
}

void voice_pending_begin(struct voice_pending *state) { state->active = 1; state->prefix = 0; }
void voice_pending_end(struct voice_pending *state) { state->active = 0; }
const char *voice_prefix(unsigned index)
{
    static const char *const prefixes[] = {"", "/s", "/p", "/i", "/g", "/raid", "/r"};
    return prefixes[index % 7];
}
struct voice_pending_result voice_pending_update(struct voice_pending *state, unsigned buttons,
    int keyboard, int new_hold)
{
    struct voice_pending_result out = {0};
    unsigned pressed = buttons & ~state->previous;
    state->previous = buttons;
    state->swallowed &= buttons;
    out.consumed = state->swallowed;
    if (keyboard || new_hold) state->active = 0;
    if (!state->active) return out;
    unsigned bit = pressed & (PAD_CROSS | PAD_CIRCLE | PAD_SQUARE | PAD_L1 | PAD_R1);
    if (!bit) return out;
    /* Swallow every simultaneous control until release; one ordered action. */
    out.consumed |= bit;
    state->swallowed |= bit;
    if (bit & PAD_CROSS) { out.actions[out.count++] = VOICE_SEND; state->active = 0; }
    else if (bit & PAD_CIRCLE) { out.actions[out.count++] = VOICE_CANCEL; state->active = 0; }
    else if (bit & PAD_SQUARE) { out.actions[out.count++] = VOICE_EDIT; state->active = 0; }
    else
    {
        state->prefix = (state->prefix + ((bit & PAD_R1) ? 1 : 6)) % 7;
        out.actions[out.count++] = VOICE_ESCAPE;
        out.actions[out.count++] = VOICE_ENTER;
        out.actions[out.count++] = VOICE_PREFIX;
        out.actions[out.count++] = VOICE_RETYPE;
    }
    return out;
}

unsigned voice_utf16(const char *input, uint16_t *out, unsigned capacity)
{
    const unsigned char *s = (const unsigned char *)input;
    unsigned count = 0;
    size_t remaining = strlen(input);
    while (remaining && count < capacity)
    {
        uint32_t cp = 0xfffd;
        unsigned n = 1;
        if (*s < 0x80) cp = *s;
        else
        {
            unsigned want = *s >= 0xc2 && *s <= 0xdf ? 2 :
                *s >= 0xe0 && *s <= 0xef ? 3 : *s >= 0xf0 && *s <= 0xf4 ? 4 : 0;
            if (want && remaining >= want)
            {
                uint32_t value = *s & (0x7f >> want);
                unsigned i;
                for (i = 1; i < want && (s[i] & 0xc0) == 0x80; i++) value = value * 64 + (s[i] & 63);
                if (i == want && value >= (want == 2 ? 0x80u : want == 3 ? 0x800u : 0x10000u) &&
                    value <= 0x10ffff && (value < 0xd800 || value > 0xdfff)) { cp = value; n = want; }
            }
        }
        if (cp == '\r' || cp == '\n') cp = ' ';
        if (cp >= 0x10000)
        {
            if (count + 2 > capacity) break;
            cp -= 0x10000;
            out[count++] = (uint16_t)(0xd800 + (cp >> 10));
            out[count++] = (uint16_t)(0xdc00 + (cp & 1023));
        }
        else out[count++] = (uint16_t)cp;
        s += n; remaining -= n;
    }
    return count;
}
size_t voice_utf8(const uint16_t *text, unsigned length, char *out, size_t capacity)
{
    size_t used = 0;
    if (!capacity) return 0;
    for (unsigned i = 0; i < length; i++)
    {
        uint32_t cp = text[i];
        if (cp >= 0xd800 && cp <= 0xdbff && i + 1 < length && text[i + 1] >= 0xdc00 && text[i + 1] <= 0xdfff)
            cp = 0x10000 + ((cp - 0xd800) << 10) + text[++i] - 0xdc00;
        else if (cp >= 0xd800 && cp <= 0xdfff) cp = 0xfffd;
        unsigned bytes = cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
        if (used + bytes >= capacity) break;
        for (unsigned n = bytes; n > 1; n--) { out[used + n - 1] = (char)(0x80 | (cp & 63)); cp >>= 6; }
        out[used] = (char)(bytes == 1 ? cp : (0xf0 << (4 - bytes)) | cp);
        used += bytes;
    }
    out[used] = 0;
    return used;
}
void voice_text_delta(const uint16_t *old, unsigned old_length, const uint16_t *text,
    unsigned length, struct voice_delta *delta)
{
    unsigned same = 0;
    while (same < old_length && same < length && old[same] == text[same]) same++;
    if (same && old[same - 1] >= 0xd800 && old[same - 1] <= 0xdbff) same--;
    delta->erase = 0;
    for (unsigned i = same; i < old_length; i++)
    {
        delta->erase++;
        if (old[i] >= 0xd800 && old[i] <= 0xdbff && i + 1 < old_length &&
            old[i + 1] >= 0xdc00 && old[i + 1] <= 0xdfff) i++;
    }
    delta->length = length - same;
    memcpy(delta->text, text + same, delta->length * sizeof(*text));
}

static int space(unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
void voice_trim_repetition(char *text)
{
    /* Compare word spans, not substrings: "there" must not eat "therefore".
     * Longest repeat first avoids leaving half of a repeated phrase behind. */
    size_t starts[VOICE_TEXT_BYTES / 2], ends[VOICE_TEXT_BYTES / 2], words, pos;
rescan:
    words = pos = 0;
    while (text[pos] && words < sizeof(starts) / sizeof(starts[0]))
    {
        while (space((unsigned char)text[pos])) pos++;
        if (!text[pos]) break;
        starts[words] = pos;
        while (text[pos] && !space((unsigned char)text[pos])) pos++;
        ends[words++] = pos;
    }
    for (size_t i = 0; i < words; i++)
    {
        size_t max = (words - i) / 2;
        for (size_t n = max; n; n--)
        {
            int same = 1;
            for (size_t j = 0; j < n; j++)
                if (ends[i + j] - starts[i + j] != ends[i + n + j] - starts[i + n + j] ||
                    memcmp(text + starts[i + j], text + starts[i + n + j], ends[i + j] - starts[i + j])) { same = 0; break; }
            if (!same) continue;
            size_t from = i + 2 * n < words ? starts[i + 2 * n] : strlen(text);
            size_t to = starts[i + n];
            memmove(text + to, text + from, strlen(text + from) + 1);
            goto rescan;
        }
    }
    size_t length = strlen(text);
    while (length && space((unsigned char)text[length - 1])) text[--length] = 0;
}
