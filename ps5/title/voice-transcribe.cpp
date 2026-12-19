/* Local-only decoding: no audio, tokens or text reach any log from here. */
#include "voice-transcribe.h"
#include "whisper.h"
#include <cstdint>
#include <cstring>

int voice_transcribe(whisper_context *ctx, const voice_decode *request, char *text, size_t size,
                     int *language_id)
{
    if (language_id) *language_id = -1;
    if (!size) return -1;
    text[0] = 0;
    if (!ctx || !request || request->count > INT32_MAX) return -1;
    const bool final = request->final;
    auto params = whisper_full_default_params(final ? WHISPER_SAMPLING_BEAM_SEARCH : WHISPER_SAMPLING_GREEDY);
    params.n_threads = 2;
    const char *language = "auto";
    if (request->language == VOICE_LANGUAGE_ENGLISH) language = "en";
    else if (!final && request->language_id >= 0 && whisper_lang_str(request->language_id))
        language = whisper_lang_str(request->language_id); /* steady partials in one script */
    params.language = language;
    params.detect_language = false;
    params.translate = false;
    params.no_context = true;
    params.single_segment = true;
    params.no_timestamps = true;
    params.print_special = params.print_progress = params.print_realtime = params.print_timestamps = false;
    /* Captions such as [Music] or (laughs) are never chat text. */
    params.suppress_blank = true;
    params.suppress_nst = true;
    params.initial_prompt = request->prompt && *request->prompt ? request->prompt : nullptr;
    params.max_tokens = voice_max_tokens(request->count);
    if (final)
    {
        /* The model was trained on whole 30-s windows: a cut window is only
         * for live previews. Beam search, then temperature fallback when the
         * result looks like a loop or has low confidence (OpenAI defaults). */
        params.audio_ctx = 0;
        params.beam_search.beam_size = 5;
        params.temperature = 0;
        params.temperature_inc = 0.2f;
    }
    else
    {
        params.audio_ctx = voice_audio_ctx(request->count);
        params.temperature = params.temperature_inc = 0;
        params.greedy.best_of = 1;
    }
    if (whisper_full(ctx, params, request->pcm, static_cast<int>(request->count))) return -1;
    size_t used = 0;
    for (int i = 0; i < whisper_full_n_segments(ctx); i++)
    {
        const char *segment = whisper_full_get_segment_text(ctx, i);
        while (segment && *segment && used + 1 < size) text[used++] = *segment++;
        if (used + 1 < size && i + 1 < whisper_full_n_segments(ctx)) text[used++] = ' ';
    }
    text[used] = 0;
    voice_clean_text(text, request->language == VOICE_LANGUAGE_ENGLISH);
    if (final) voice_trim_repetition(text);
    if (language_id) *language_id = whisper_full_lang_id(ctx);
    return 0;
}
