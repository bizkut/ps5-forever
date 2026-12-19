#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../title/voice-state.h"
#include "../../title/input.h"

static void holds(void)
{
    struct voice_hold state = {0};
    struct voice_hold_result out;
    out = voice_hold_update(&state, 1, 1, 1, 7, 100, 100, 0, 1);
    assert(out.actions == VOICE_CAPTURE && out.suppress_touch && out.suppress_motion);
    /* Slop is radial from the press origin, not accumulated finger travel. */
    out = voice_hold_update(&state, 1, 1, 1, 7, 180, 100, 399000, 1);
    assert(!out.actions && out.suppress_touch && voice_hold_max_move(&state) == 80);
    out = voice_hold_update(&state, 0, 1, 0, 0, 0, 0, 399000, 1);
    assert(out.actions == (VOICE_DISCARD | VOICE_CLICK) && out.ended == VOICE_DEFERRED);
    assert(voice_hold_max_move(&state) == 80);
    voice_hold_update(&state, 1, 1, 1, 7, 100, 100, 500000, 1);
    out = voice_hold_update(&state, 1, 1, 1, 7, 180, 100, 900000, 0);
    assert(out.actions == VOICE_START && state.phase == VOICE_RECORDING && state.enabled);
    /* After RECORDING starts, arbitrary motion/contact changes stay consumed:
     * no transition to drag and no mouse-down action is ever possible. */
    for (unsigned i = 0; i < 4; i++)
    {
        out = voice_hold_update(&state, 1, 1, i % 3, 20 + i, 1800, 1000, 901000 + i * 1000, 0);
        assert(!out.actions && out.suppress_touch && out.suppress_motion && state.phase == VOICE_RECORDING);
    }
    out = voice_hold_update(&state, 0, 1, 0, 0, 0, 0, 906000, 0);
    assert(out.actions == VOICE_FINISH && out.suppress_touch && out.suppress_motion && out.ended == VOICE_RECORDING);
    voice_hold_update(&state, 1, 1, 1, 7, 100, 100, 1000000, 1);
    out = voice_hold_update(&state, 1, 1, 1, 7, 181, 100, 1399000, 1);
    assert(out.actions == VOICE_DISCARD && !out.suppress_touch && !out.suppress_motion);
    assert(voice_hold_max_move(&state) == 81);
    voice_hold_update(&state, 1, 1, 1, 7, 100, 100, 1400000, 1);
    assert(voice_hold_max_move(&state) == 81); /* Returning cannot erase the peak. */
    out = voice_hold_update(&state, 0, 1, 0, 0, 0, 0, 1500000, 1);
    assert(!out.actions && out.ended == VOICE_DRAG);
    out = voice_hold_update(&state, 1, 1, 2, 7, 100, 100, 1600000, 1);
    assert(!out.actions && !out.suppress_touch);
    out = voice_hold_update(&state, 1, 1, 1, 8, 1500, 600, 2000000, 1);
    assert(!out.actions && state.phase == VOICE_PASSTHROUGH);
    voice_hold_update(&state, 0, 1, 0, 0, 0, 0, 2000001, 1);
    for (unsigned i = 0; i < 10; i++)
    {
        out = voice_hold_update(&state, i < 9, 1, i % 3, i, i * 100, i * 20, 3000000 + i * 400000, 0);
        assert(!out.actions && !out.suppress_motion && !out.suppress_touch);
    }
    voice_hold_update(&state, 1, 1, 1, 7, 10, 10, 8000000, 1);
    out = voice_hold_update(&state, 0, 0, 0, 0, 0, 0, 8000100, 1);
    assert(out.actions == VOICE_DISCARD && !(out.actions & VOICE_CLICK));
    voice_hold_update(&state, 1, 1, 1, 7, 10, 10, 9000000, 1);
    out = voice_hold_update(&state, 0, 1, 0, 0, 0, 0, 9400000, 1);
    assert(out.actions == (VOICE_START | VOICE_FINISH));
    voice_hold_update(&state, 1, 1, 1, 7, 10, 10, 10000000, 1);
    out = voice_hold_update(&state, 1, 1, 1, 7, 100, 100, 10400000, 1);
    assert(out.actions == VOICE_START); /* Movement must win only before 400 ms. */
    voice_hold_update(&state, 0, 1, 0, 0, 0, 0, 10401000, 1);
    voice_hold_update(&state, 1, 1, 1, 7, 100, 100, 11000000, 1);
    for (unsigned i = 0; i < 8; i++)
    {
        out = voice_hold_update(&state, 1, 1, 1, 7, i & 1 ? 50 : 150, 100, 11010000 + i * 40000, 1);
        assert(!out.actions && out.suppress_touch);
    }
    out = voice_hold_update(&state, 1, 1, 1, 7, 100, 100, 11400000, 1);
    assert(out.actions == VOICE_START && voice_hold_max_move(&state) == 50);
    voice_hold_update(&state, 0, 1, 0, 0, 0, 0, 11401000, 1);
    /* A contact ID or count change establishes a new origin, not a drag. */
    voice_hold_update(&state, 1, 1, 1, 7, 100, 100, 12000000, 1);
    out = voice_hold_update(&state, 1, 1, 1, 8, 1500, 800, 12100000, 1);
    assert(!out.actions && out.suppress_touch && !voice_hold_max_move(&state));
    out = voice_hold_update(&state, 1, 1, 1, 8, 1580, 800, 12200000, 1);
    assert(!out.actions && voice_hold_max_move(&state) == 80);
    out = voice_hold_update(&state, 1, 1, 2, 8, 100, 100, 12250000, 1);
    assert(!out.actions && out.suppress_touch && state.x == 100 && state.y == 100);
    out = voice_hold_update(&state, 1, 1, 0, 0, 0, 0, 12300000, 1);
    assert(!out.actions && out.suppress_touch);
    out = voice_hold_update(&state, 1, 1, 1, 9, 1800, 900, 12350000, 1);
    assert(!out.actions && out.suppress_touch);
    out = voice_hold_update(&state, 1, 1, 1, 9, 1800, 900, 12400000, 1);
    assert(out.actions == VOICE_START && voice_hold_max_move(&state) == 80);
    voice_hold_update(&state, 0, 1, 0, 0, 0, 0, 12401000, 1);
    /* A diagonal exactly on the circle is accepted; beyond it is movement. */
    voice_hold_update(&state, 1, 1, 1, 7, 100, 100, 13000000, 1);
    out = voice_hold_update(&state, 1, 1, 1, 7, 164, 148, 13100000, 1);
    assert(!out.actions && voice_hold_max_move(&state) == 80);
    out = voice_hold_update(&state, 1, 1, 1, 7, 165, 148, 13200000, 1);
    assert(out.actions == VOICE_DISCARD && state.phase == VOICE_DRAG && voice_hold_max_move(&state) == 81);
}
static void pending(void)
{
    struct voice_pending state = {0};
    const unsigned buttons[] = {PAD_CROSS, PAD_CIRCLE, PAD_SQUARE};
    const enum voice_pending_action expected[] = {VOICE_SEND, VOICE_CANCEL, VOICE_EDIT};
    for (unsigned i = 0; i < 3; i++)
    {
        voice_pending_begin(&state);
        struct voice_pending_result out = voice_pending_update(&state, buttons[i] | PAD_TRIANGLE, 0, 0);
        assert(out.consumed == buttons[i] && out.count == 1 && out.actions[0] == expected[i]);
        assert(!state.active);
        out = voice_pending_update(&state, buttons[i], 0, 0);
        assert(out.consumed == buttons[i] && !out.count);
        voice_pending_update(&state, 0, 0, 0);
    }
    voice_pending_begin(&state);
    for (unsigned i = 1; i <= 7; i++)
    {
        struct voice_pending_result out = voice_pending_update(&state, PAD_R1 | PAD_UP, 0, 0);
        assert(out.consumed == PAD_R1 && out.count == 4 && state.active && state.prefix == i % 7);
        assert(out.actions[0] == VOICE_ESCAPE && out.actions[1] == VOICE_ENTER &&
            out.actions[2] == VOICE_PREFIX && out.actions[3] == VOICE_RETYPE);
        voice_pending_update(&state, 0, 0, 0);
    }
    voice_pending_update(&state, PAD_L1, 0, 0);
    assert(state.prefix == 6 && !strcmp(voice_prefix(state.prefix), "/r"));
    voice_pending_update(&state, 0, 1, 0);
    assert(!state.active);
    voice_pending_begin(&state);
    assert(!voice_pending_update(&state, PAD_CROSS, 0, 1).count && !state.active);
}
static void text(void)
{
    uint16_t old[VOICE_TEXT_UNITS], next[VOICE_TEXT_UNITS];
    struct voice_delta delta;
    unsigned a = voice_utf16("Hi \xf0\x9f\x98\x80 world", old, VOICE_TEXT_UNITS);
    unsigned b = voice_utf16("Hi \xf0\x9f\x98\x83!", next, VOICE_TEXT_UNITS);
    voice_text_delta(old, a, next, b, &delta);
    assert(delta.erase == 7 && delta.length == 3 && delta.text[0] == 0xd83d && delta.text[1] == 0xde03);
    char back[VOICE_TEXT_BYTES];
    voice_utf8(next, b, back, sizeof(back));
    assert(!strcmp(back, "Hi \xf0\x9f\x98\x83!"));
    a = voice_utf16("caf\xc3\xa9\n", old, VOICE_TEXT_UNITS);
    assert(a == 5 && old[3] == 0xe9 && old[4] == ' ');
    assert(!voice_utf16("\xf0\x9f\x98\x80", old, 1));
    assert(voice_utf16("\xc0\x80", old, 2) == 2 && old[0] == 0xfffd && old[1] == 0xfffd);
    voice_text_delta(next, b, next, b, &delta);
    assert(!delta.erase && !delta.length);
    const char *input[] = {" hello hello hello", "go now go now go now!", "one two three one two three one two three",
        "there therefore", "hello world", "a a a a b b b", "\xe4\xbd\xa0 \xe4\xbd\xa0"};
    const char *output[] = {" hello", "go now go now!", "one two three", "there therefore", "hello world", "a b", "\xe4\xbd\xa0"};
    for (unsigned i = 0; i < sizeof(input) / sizeof(input[0]); i++)
    {
        strcpy(back, input[i]); voice_trim_repetition(back); assert(!strcmp(back, output[i]));
    }
}
static uint32_t noise_state = 1;
static float noise(float amplitude)
{
    noise_state = noise_state * 1664525u + 1013904223u;
    return amplitude * ((float)(noise_state >> 8) / 8388608.0f - 1.0f);
}
/* A voiced-like burst: two harmonics with a slow envelope. */
static void burst(float *pcm, size_t begin, size_t end, float amplitude)
{
    for (size_t i = begin; i < end; i++)
    {
        float t = (float)(i - begin) / 16000.0f;
        float phase = t * 180.0f, phase2 = t * 540.0f;
        phase -= (float)(int)phase; phase2 -= (float)(int)phase2;
        float a = phase < 0.5f ? 4 * phase - 1 : 3 - 4 * phase;
        float b = phase2 < 0.5f ? 4 * phase2 - 1 : 3 - 4 * phase2;
        pcm[i] += amplitude * (0.7f * a + 0.3f * b);
    }
}
static float span_rms(const float *pcm, size_t begin, size_t end)
{
    double sum = 0;
    for (size_t i = begin; i < end; i++) sum += (double)pcm[i] * pcm[i];
    double mean = sum / (double)(end - begin), root = mean > 1 ? mean : 1;
    for (int i = 0; i < 60; i++) root = 0.5 * (root + mean / root);
    return (float)root;
}
static void conditioning(void)
{
    static float pcm[16000 * 40], frames[4096];
    struct voice_span span;
    /* 1 s of quiet hiss, 1.5 s of quiet speech, 1 s of hiss: trimmed and boosted. */
    for (size_t i = 0; i < 56000; i++) pcm[i] = noise(0.0005f);
    burst(pcm, 16000, 40000, 0.01f);
    span = voice_condition(pcm, 56000, frames, 4096);
    assert(span.speech && span.gain > 5.0f && span.gain <= 31.6f);
    assert(span.begin >= 16000 - 4800 - 640 && span.begin <= 16000 - 4800 + 640);
    assert(span.end >= 40000 + 6400 - 640 && span.end <= 40000 + 6400 + 640);
    float rms = span_rms(pcm, 16000, 40000);
    assert(rms > 0.07f && rms < 0.14f); /* about -20 dBFS after gain */
    for (size_t i = span.begin; i < span.end; i++) assert(pcm[i] > -1.0f && pcm[i] < 1.0f);
    /* Silence, digital zero and steady hiss carry no speech. */
    memset(pcm, 0, sizeof(float) * 48000);
    span = voice_condition(pcm, 48000, frames, 4096);
    assert(!span.speech && span.begin == 0 && span.end == 48000 && span.gain == 1.0f);
    for (size_t i = 0; i < 48000; i++) pcm[i] = noise(0.02f);
    assert(!voice_condition(pcm, 48000, frames, 4096).speech);
    for (size_t i = 0; i < 48000; i++) pcm[i] = noise(0.0003f);
    assert(!voice_condition(pcm, 48000, frames, 4096).speech);
    /* A one-frame click, like pressing the sticks, is not speech either. */
    for (size_t i = 0; i < 48000; i++) pcm[i] = noise(0.0003f);
    for (size_t i = 8000; i < 8200; i++) pcm[i] = (i & 1) ? 0.8f : -0.8f;
    assert(!voice_condition(pcm, 48000, frames, 4096).speech);
    /* ...and it does not move the start of real speech. */
    burst(pcm, 24000, 40000, 0.05f);
    span = voice_condition(pcm, 48000, frames, 4096);
    assert(span.speech && span.begin >= 24000 - 4800 - 640);
    /* A DC offset is removed, and loud speech is never attenuated. */
    for (size_t i = 0; i < 48000; i++) pcm[i] = 0.3f + noise(0.0003f);
    burst(pcm, 16000, 32000, 0.5f);
    span = voice_condition(pcm, 48000, frames, 4096);
    assert(span.speech && span.gain == 1.0f);
    assert(pcm[47000] > -0.01f && pcm[47000] < 0.01f);
    /* Speech from the first sample keeps the start. */
    for (size_t i = 0; i < 48000; i++) pcm[i] = noise(0.0003f);
    burst(pcm, 0, 24000, 0.05f);
    span = voice_condition(pcm, 48000, frames, 4096);
    assert(span.speech && span.begin == 0 && span.end >= 24000 + 6400 - 640 && span.end <= 24000 + 6400 + 640);
    /* A tiny scratch widens frames (0.625 s here) instead of failing; phrases
     * must then outlast three frames to pass the click filter. */
    for (size_t i = 0; i < 16000 * 40; i++) pcm[i] = noise(0.0003f);
    for (size_t at = 16000 * 5; at < 16000 * 35; at += 48000) burst(pcm, at, at + 32000, 0.05f);
    span = voice_condition(pcm, 16000 * 40, frames, 64);
    assert(span.speech && span.begin >= 16000 * 5 - 4800 - 10000 && span.begin <= 16000 * 5);
    assert(span.end >= 16000 * 34 && span.end <= 16000 * 34 + 6400 + 20000);
    assert(!voice_condition(NULL, 10, frames, 4096).speech && !voice_condition(pcm, 10, frames, 0).speech);
}
static void clean(const char *input, int latin, const char *expected)
{
    char text[VOICE_TEXT_BYTES];
    strcpy(text, input);
    voice_clean_text(text, latin);
    if (strcmp(text, expected)) { fprintf(stderr, "clean '%s' -> '%s' (want '%s')\n", input, text, expected); assert(0); }
}
static void cleaning(void)
{
    clean(" Hello there.", 0, "Hello there.");
    clean("[BLANK_AUDIO]", 0, "");
    clean(" (upbeat music) Ready to pull? [Music]", 1, "Ready to pull?");
    clean("Wait (laughs) , go!", 0, "Wait, go!");
    clean("\xe2\x99\xaa la la \xe2\x99\xaa", 0, "la la");
    clean("ok\x01\x7f\xc2\x85 now", 0, "ok now");
    clean("tank\xef\xbf\xbd heal", 0, "tank heal");
    clean("half \xe4\xbd", 0, "half");                       /* truncated UTF-8 */
    clean("bad \xc0\x80 bytes \xed\xa0\x80!", 0, "bad bytes!");
    clean("don\xe2\x80\x99t \xe2\x80\x9cpull\xe2\x80\x9d \xe2\x80\x94 wait\xe2\x80\xa6", 1, "don't \"pull\" - wait...");
    clean("caf\xc3\xa9 na\xc3\xafve \xc8\x99i", 1, "caf\xc3\xa9 na\xc3\xafve \xc8\x99i"); /* Latin Extended stays */
    clean("hello \xe4\xbd\xa0\xe5\xa5\xbd world", 1, "hello world");
    clean("\xd0\x9f\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82", 1, "");
    clean("\xd0\x9f\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82", 0, "\xd0\x9f\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82");
    clean("\xe4\xbd\xa0\xe5\xa5\xbd\xef\xbc\x88\xe9\x9f\xb3\xe6\xa5\xbd\xef\xbc\x89", 0, "\xe4\xbd\xa0\xe5\xa5\xbd");
    clean("unclosed [caption that never ends", 0, "unclosed");
    clean("stray ] bracket", 0, "stray bracket");
    clean("a\t\tb\n\nc\xc2\xa0" "d\xe2\x80\x8b" "e", 0, "a b c de");
    clean("", 1, "");
}
static void prompts(void)
{
    char out[VOICE_PROMPT_BYTES];
    assert(voice_prompt(VOICE_LANGUAGE_AUTO, NULL, out, sizeof(out)) == 0 && !out[0]);
    size_t base = voice_prompt(VOICE_LANGUAGE_ENGLISH, NULL, out, sizeof(out));
    assert(base > 20 && strstr(out, "raid") && out[base - 1] == '.');
    voice_prompt(VOICE_LANGUAGE_AUTO, "# my guild\nThrall\r\n  Jaina Proudmoore , Stormwind;;\n\n", out, sizeof(out));
    assert(!strcmp(out, "Thrall, Jaina Proudmoore, Stormwind."));
    voice_prompt(VOICE_LANGUAGE_ENGLISH, "Thrall", out, sizeof(out));
    assert(strstr(out, "raid") && !strcmp(out + base, " Thrall."));
    voice_prompt(VOICE_LANGUAGE_AUTO, "bad\x01name,ok", out, sizeof(out));
    assert(!strcmp(out, "ok."));
    /* Whole entries only, always terminated within the buffer. */
    char small[16];
    voice_prompt(VOICE_LANGUAGE_AUTO, "Thrall, Jaina Proudmoore", small, sizeof(small));
    assert(!strcmp(small, "Thrall."));
    voice_prompt(VOICE_LANGUAGE_ENGLISH, "Thrall", small, sizeof(small));
    assert(!strcmp(small, "Thrall."));
    assert(voice_prompt(VOICE_LANGUAGE_ENGLISH, "x", small, 0) == 0);
}
int main(void)
{
    holds(); pending(); text();
    assert(!voice_setting_enabled(NULL) && !voice_setting_enabled("") && !voice_setting_enabled("voice=off"));
    assert(voice_setting_enabled("other=on\nvoice=on\t") && !voice_setting_enabled("voice=one"));
    assert(!voice_setting_enabled("voice=on voice=off"));
    assert(!voice_setting_enabled("voice=on voice=on"));
    assert(voice_audio_ctx(1) == 512 && voice_audio_ctx(20481) == 512 && voice_audio_ctx(512u * 320) == 512);
    assert(voice_audio_ctx(512u * 320 + 1) == 576);
    assert(voice_audio_ctx(480000) == 1500 && voice_audio_ctx((size_t)-1) == 1500);
    assert(voice_audio_ctx(1472u * 320) == 1472 && voice_audio_ctx(1472u * 320 + 1) == 1500);
    assert(voice_max_tokens(1) == 26 && voice_max_tokens(16000) == 26 && voice_max_tokens(16001) == 36);
    assert(voice_max_tokens(320000) == 216 && voice_max_tokens(320001) == 224);
    assert(voice_max_tokens(576000) == 224 && voice_max_tokens((size_t)-1) == 224);
    assert(voice_setting_language(NULL) == VOICE_LANGUAGE_AUTO && voice_setting_language("voice=on") == VOICE_LANGUAGE_AUTO);
    assert(voice_setting_language("voice=on\nvoice_language=en\n") == VOICE_LANGUAGE_ENGLISH);
    assert(voice_setting_language("voice_language=auto") == VOICE_LANGUAGE_AUTO);
    assert(voice_setting_language("voice_language=english") == VOICE_LANGUAGE_AUTO);
    assert(voice_setting_language("voice_language=en voice_language=en") == VOICE_LANGUAGE_AUTO);
    assert(voice_setting_enabled("voice_language=en voice=on")); /* keys never alias */
    conditioning(); cleaning(); prompts();
    int16_t samples[256] = {0};
    assert(!voice_pcm_nonzero(samples, 256)); samples[255] = -1; assert(voice_pcm_nonzero(samples, 256));
    puts("title voice policy: ok");
    return 0;
}
