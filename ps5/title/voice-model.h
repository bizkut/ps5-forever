/* Pinned first-use model shared by the maintenance downloader and game parent. */
#ifndef FOREVER_VOICE_MODEL_H
#define FOREVER_VOICE_MODEL_H
#include <stdint.h>
#define FOREVER_VOICE_MODEL_PATH "/data/forever/voice/ggml-large-v3-turbo-q5_0.bin"
#define FOREVER_VOICE_MODEL_BYTES UINT64_C(574041195)
#define FOREVER_VOICE_MODEL_SHA256 "394221709cd5ad1f40c46e6031ca61bce88931e6e088c188294c6d5a55ffa7e2"
#define FOREVER_VOICE_MODEL_URL "https://huggingface.co/ggerganov/whisper.cpp/resolve/5359861c739e955e79d9a303bcbc70fb988958b1/ggml-large-v3-turbo-q5_0.bin"
/* The previous pin keeps Voice-to-Text working after an update until the user
 * downloads the model above (Voice-to-Text Off, then On); a verified download
 * deletes it. */
#define FOREVER_VOICE_PREVIOUS_MODEL_PATH "/data/forever/voice/ggml-small-q5_1.bin"
#define FOREVER_VOICE_PREVIOUS_MODEL_BYTES UINT64_C(190085487)
/* The menu writes voice=on|off and voice_language=auto|en here. */
#define FOREVER_VOICE_SETTING_PATH "/data/forever/prefix/drive_c/wineps5-voice.txt"
/* Optional names and terms (C:\Forever\voice-words.txt), one per line or comma. */
#define FOREVER_VOICE_WORDS_PATH "/data/forever/prefix/drive_c/Forever/voice-words.txt"
#endif
