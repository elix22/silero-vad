# svad: Silero VAD in plain C for Sokol.NET (branch `sokol-dev`)

`master` mirrors [snakers4/silero-vad](https://github.com/snakers4/silero-vad) untouched. This branch adds **svad**: the 16 kHz
Silero VAD v5 network (`src/silero_vad/data/silero_vad.onnx`) in plain C, with no ONNX runtime, built for every Sokol.NET platform,
and its C# bindings. Silero VAD is MIT, Copyright (c) 2020-present Silero Team (`LICENSE`).

| Path | What |
|---|---|
| `sokol/include/svad.h`, `sokol/src/svad.c` | the network: reflection pad, a fixed spectrum (258 x 256, step 128), four convolutions of 3 with ReLU, one LSTM cell of 128, a sigmoid. Vector code for NEON, WebAssembly SIMD and SSE, a plain loop elsewhere |
| `sokol/weights/silero_vad16k.bin` | the 16 kHz weights ("SVAD", version 5, float32), made by `sokol/tools/onnx_weights.py` from the ONNX file (no onnx package needed) |
| `sokol/CMakeLists.txt` | the library `svad` (shared; static on the web; a framework on iOS) |
| `scripts/build-svad-*.sh`, `build-svad-windows.ps1` | one build per platform into `libs/<platform>/...` (local builds are for debugging; `libs/` is committed by CI only) |
| `sokol/bindgen/` | copies of Sokol.NET's generator (`gen_csharp.py`, `gen_ir.py`, `gen_util.py`) + `gen_svad.py` |
| `bindings/csharp/SVad.cs` | the generated bindings (namespace `Sokol`, class `SVad`) |
| `sokol/checks/` | `probe/` (C) and `csprobe/` (C# through the bindings) on `tests/data/test.wav`; `compare.py` against `expected_chances.txt`, the chances `silero_vad.onnx` gives (ONNX Runtime 1.31.1); `exportcheck.py` |
| `.github/workflows/` | `build-libs.yml` (checks + every library, then commits `libs/`), `generate-bindings.yml` |

API: `svad_model_create(bytes, size)` once (the weights, shared), `svad_create(model)` per stream, `svad_push(s, pcm16, count)`
(1 while a voice is on: starts above 0.5, ends below 0.35), `svad_chance(s)` (the last 32 ms), `svad_reset`, `svad_destroy`,
`svad_model_destroy`. Input: 16-bit mono at 16 kHz, any count of samples; one chance per 512 samples.

Speed (one 512-sample chunk, Apple M-series): 0.11 ms native, 0.12 ms in WebAssembly with SIMD (0.22 ms without).
