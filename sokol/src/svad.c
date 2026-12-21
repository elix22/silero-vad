/* svad: Silero VAD v5 at 16 kHz in plain C. The network, as in silero_vad.onnx: 64 samples of the chunk before + 512 new ones, padded by
   reflection to 640; a fixed spectrum (258 filters of 256, step 128: 4 frames of 129 magnitudes); four convolutions of 3 with ReLU
   (129-128, 128-64 step 2, 64-64 step 2, 64-128); one LSTM cell of 128; ReLU, one weight per cell and a sigmoid. */
#define SVAD_BUILD
#include "svad.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#elif defined(__wasm_simd128__)
#include <wasm_simd128.h>
#elif defined(__SSE__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

enum { N = 512, C = 64, P = C + N + 64, H = 128 };
enum { BASIS = 258 * 256, W0 = 128 * 129 * 3, W1 = 64 * 128 * 3, W2 = 64 * 64 * 3, W3 = 128 * 64 * 3, WI = 4 * H * H };
enum { TOTAL = BASIS + W0 + 128 + W1 + 64 + W2 + 64 + W3 + 128 + WI + WI + 4 * H + 4 * H + H + 1 };

struct svad_model { float* all; const float *basis, *w0, *b0, *w1, *b1, *w2, *b2, *w3, *b3, *wih, *whh, *bih, *bhh, *wd; float bd; };
struct svad
{
    const svad_model* m;
    float h[H], c[H], x[P], buf[N], mag[129 * 4], e0[128 * 4], e1[64 * 2], e2[64], e3[128], g[4 * H], chance;
    int n, on;
};

/* a dot product of n floats (n a multiple of 4 here) */
static float dot(const float* a, const float* b, int n)
{
    int k = 0; float r = 0;
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
    float32x4_t s0 = vdupq_n_f32(0), s1 = vdupq_n_f32(0);
    for (; k + 8 <= n; k += 8) { s0 = vmlaq_f32(s0, vld1q_f32(a + k), vld1q_f32(b + k)); s1 = vmlaq_f32(s1, vld1q_f32(a + k + 4), vld1q_f32(b + k + 4)); }
    s0 = vaddq_f32(s0, s1); float t[4]; vst1q_f32(t, s0); r = t[0] + t[1] + t[2] + t[3];
#elif defined(__wasm_simd128__)
    v128_t s0 = wasm_f32x4_splat(0), s1 = wasm_f32x4_splat(0);
    for (; k + 8 <= n; k += 8) { s0 = wasm_f32x4_add(s0, wasm_f32x4_mul(wasm_v128_load(a + k), wasm_v128_load(b + k))); s1 = wasm_f32x4_add(s1, wasm_f32x4_mul(wasm_v128_load(a + k + 4), wasm_v128_load(b + k + 4))); }
    s0 = wasm_f32x4_add(s0, s1); r = wasm_f32x4_extract_lane(s0, 0) + wasm_f32x4_extract_lane(s0, 1) + wasm_f32x4_extract_lane(s0, 2) + wasm_f32x4_extract_lane(s0, 3);
#elif defined(__SSE__) || defined(_M_X64)
    __m128 s0 = _mm_setzero_ps(), s1 = _mm_setzero_ps();
    for (; k + 8 <= n; k += 8) { s0 = _mm_add_ps(s0, _mm_mul_ps(_mm_loadu_ps(a + k), _mm_loadu_ps(b + k))); s1 = _mm_add_ps(s1, _mm_mul_ps(_mm_loadu_ps(a + k + 4), _mm_loadu_ps(b + k + 4))); }
    s0 = _mm_add_ps(s0, s1); float t[4]; _mm_storeu_ps(t, s0); r = t[0] + t[1] + t[2] + t[3];
#endif
    for (; k < n; k++) r += a[k] * b[k];
    return r;
}

static float sig(float v) { return 1.0f / (1.0f + expf(-v)); }

/* A convolution of 3 with one zero on each side, then ReLU: in [ci][len] -> out [co][olen]. The weights of one output: [ci][3]. */
static void conv(const float* x, int ci, int len, const float* w, const float* b, int co, int step, float* y, int olen)
{
    for (int o = 0; o < co; o++)
        for (int t = 0; t < olen; t++)
        {
            float a = b[o]; const float* wo = w + o * ci * 3;
            for (int i = 0; i < ci; i++)
            {
                const float* xi = x + i * len; const float* wk = wo + i * 3;
                for (int k = 0; k < 3; k++) { int p = t * step + k - 1; if (p >= 0 && p < len) a += wk[k] * xi[p]; }
            }
            y[o * olen + t] = a > 0 ? a : 0;
        }
}

svad_model* svad_model_create(const void* data, int size)
{
    const unsigned char* d = (const unsigned char*)data;
    if (!d || size != 8 + TOTAL * 4 || memcmp(d, "SVAD", 4) != 0) return NULL;
    svad_model* m = (svad_model*)calloc(1, sizeof *m); if (!m) return NULL;
    m->all = (float*)malloc(TOTAL * sizeof(float)); if (!m->all) { free(m); return NULL; }
    memcpy(m->all, d + 8, TOTAL * sizeof(float));
    const float* p = m->all;
    m->basis = p; p += BASIS; m->w0 = p; p += W0; m->b0 = p; p += 128; m->w1 = p; p += W1; m->b1 = p; p += 64; m->w2 = p; p += W2; m->b2 = p; p += 64;
    m->w3 = p; p += W3; m->b3 = p; p += 128; m->wih = p; p += WI; m->whh = p; p += WI; m->bih = p; p += 4 * H; m->bhh = p; p += 4 * H; m->wd = p; p += H; m->bd = *p;
    return m;
}

void svad_model_destroy(svad_model* m) { if (m) { free(m->all); free(m); } }

svad* svad_create(const svad_model* m)
{
    if (!m) return NULL;
    svad* s = (svad*)calloc(1, sizeof *s); if (s) s->m = m;
    return s;
}

void svad_destroy(svad* s) { free(s); }

void svad_reset(svad* s) { const svad_model* m = s->m; memset(s, 0, sizeof *s); s->m = m; }

float svad_chance(const svad* s) { return s->chance; }

static float step(svad* s)
{
    const svad_model* m = s->m; float* x = s->x;
    /* the 64 samples before (x[0..63], kept from the last chunk), the new 512, then 64 by reflection (the edge sample not repeated) */
    memcpy(x + C, s->buf, N * sizeof(float));
    for (int j = 0; j < 64; j++) x[C + N + j] = x[C + N - 2 - j];
    for (int t = 0; t < 4; t++)
        for (int ch = 0; ch < 129; ch++)
        {
            float re = dot(m->basis + ch * 256, x + t * 128, 256), im = dot(m->basis + (ch + 129) * 256, x + t * 128, 256);
            s->mag[ch * 4 + t] = sqrtf(re * re + im * im);
        }
    conv(s->mag, 129, 4, m->w0, m->b0, 128, 1, s->e0, 4);
    conv(s->e0, 128, 4, m->w1, m->b1, 64, 2, s->e1, 2);
    conv(s->e1, 64, 2, m->w2, m->b2, 64, 2, s->e2, 1);
    conv(s->e2, 64, 1, m->w3, m->b3, 128, 1, s->e3, 1);
    memmove(x, x + N, C * sizeof(float)); /* the next chunk's 64 samples before: the last 64 of this one */
    for (int j = 0; j < 4 * H; j++) s->g[j] = m->bih[j] + m->bhh[j] + dot(m->wih + j * H, s->e3, H) + dot(m->whh + j * H, s->h, H);
    float y = m->bd;
    for (int k = 0; k < H; k++)
    {
        float i = sig(s->g[k]), f = sig(s->g[H + k]), g = tanhf(s->g[2 * H + k]), o = sig(s->g[3 * H + k]);
        s->c[k] = f * s->c[k] + i * g; s->h[k] = o * tanhf(s->c[k]);
        y += m->wd[k] * (s->h[k] > 0 ? s->h[k] : 0);
    }
    return sig(y);
}

int svad_push(svad* s, const int16_t* pcm, int count)
{
    for (int i = 0; i < count; i++)
    {
        s->buf[s->n++] = pcm[i] / 32768.0f;
        if (s->n < N) continue;
        s->n = 0; s->chance = step(s); s->on = s->chance > (s->on ? 0.35f : 0.5f);
    }
    return s->on;
}
