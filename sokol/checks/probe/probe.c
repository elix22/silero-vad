/* The C library on a 16 kHz, 16-bit mono WAV: one chance per 512 samples, as sokol/checks/expected_chances.txt (silero_vad.onnx) has them.
   probe <weights.bin> <test.wav>; with -t, the time per 512 samples on stderr. */
#include "svad.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static unsigned char* load(const char* p, long* n)
{
    FILE* f = fopen(p, "rb"); if (!f) { fprintf(stderr, "cannot open %s\n", p); exit(1); }
    fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char* b = (unsigned char*)malloc(*n); if (fread(b, 1, *n, f) != (size_t)*n) exit(1); fclose(f); return b;
}
int main(int argc, char** argv)
{
    int timing = argc > 3 && strcmp(argv[3], "-t") == 0;
    long wn, an; unsigned char* w = load(argv[1], &wn); unsigned char* a = load(argv[2], &an);
    long at = 12; const int16_t* pcm = NULL; long count = 0;   /* the "data" chunk of the WAV */
    while (at + 8 <= an) { long size = a[at + 4] | a[at + 5] << 8 | a[at + 6] << 16 | (long)a[at + 7] << 24; if (memcmp(a + at, "data", 4) == 0) { pcm = (const int16_t*)(a + at + 8); count = size / 2; break; } at += 8 + size + (size & 1); }
    if (!pcm) { fprintf(stderr, "no data chunk\n"); return 1; }
    svad_model* m = svad_model_create(w, (int)wn); if (!m) { fprintf(stderr, "not a weights file\n"); return 1; }
    svad* s = svad_create(m); clock_t t0 = clock(); long chunks = 0;
    for (long i = 0; i + 512 <= count; i += 512) { svad_push(s, pcm + i, 512); printf("%.6f\n", svad_chance(s)); chunks++; }
    if (timing) fprintf(stderr, "%.4f ms per 512 samples\n", (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC / chunks);
    svad_destroy(s); svad_model_destroy(m); return 0;
}
