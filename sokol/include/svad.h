/* svad: Silero VAD v5 at 16 kHz in plain C (github.com/snakers4/silero-vad, MIT, Copyright (c) 2020-present Silero Team).
   Is there a voice in 16-bit, 16 kHz sound: a chance for every 512 samples (32 ms), the same network as silero_vad.onnx's 16 kHz branch.
   The weights are a file ("SVAD", version 5, then float32 arrays), shared by every stream; each stream keeps its own state. */
#ifndef SVAD_H
#define SVAD_H
#include <stdint.h>

#if defined(_WIN32) && defined(SVAD_BUILD)
#define SVAD_API __declspec(dllexport)
#elif defined(_WIN32)
#define SVAD_API
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
#define SVAD_API EMSCRIPTEN_KEEPALIVE
#else
#define SVAD_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct svad_model svad_model; /* the weights */
typedef struct svad svad;             /* one stream */

/* The weights from the bytes of the weights file (copied); NULL when they are not one. */
SVAD_API svad_model* svad_model_create(const void* data, int size);
SVAD_API void svad_model_destroy(svad_model* m);

SVAD_API svad* svad_create(const svad_model* m);
SVAD_API void svad_destroy(svad* s);
SVAD_API void svad_reset(svad* s);

/* Sound in (any count of samples); returns 1 while a voice is on (above 0.5 it starts, below 0.35 it ends: Silero's own thresholds), else 0. */
SVAD_API int svad_push(svad* s, const int16_t* pcm, int count);
/* The chance of a voice in the last 512 samples. */
SVAD_API float svad_chance(const svad* s);

#ifdef __cplusplus
}
#endif
#endif
