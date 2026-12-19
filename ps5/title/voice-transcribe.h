/* Whisper decoding policy, free of platform calls so the host can run it. */
#ifndef FOREVER_TITLE_VOICE_TRANSCRIBE_H
#define FOREVER_TITLE_VOICE_TRANSCRIBE_H
#include <stddef.h>
#include "voice-state.h"

struct whisper_context;
struct voice_decode
{
    const float *pcm;       /* conditioned span, 16 kHz mono */
    size_t count;
    int final;              /* final: full window, beam search with fallback */
    enum voice_language language;
    int language_id;        /* Auto partials: a language already detected, or -1 */
    const char *prompt;     /* NULL or empty for none */
};
/* Writes cleaned text and returns 0, or -1 when Whisper fails. language_id
 * receives the language decoded (detected in Auto), or -1. */
int voice_transcribe(struct whisper_context *, const struct voice_decode *,
                     char *text, size_t size, int *language_id);
#endif
