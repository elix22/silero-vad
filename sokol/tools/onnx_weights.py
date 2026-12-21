#!/usr/bin/env python3
"""The 16 kHz weights of src/silero_vad/data/silero_vad.onnx into sokol/weights/silero_vad16k.bin ("SVAD", version 5, then float32 arrays in
the order svad.c reads them). No onnx package: a minimal protobuf reader. Run: python3 sokol/tools/onnx_weights.py [model.onnx] [out.bin]"""
import struct, sys
def varint(b, i):
    r = s = 0
    while True:
        c = b[i]; i += 1; r |= (c & 0x7f) << s; s += 7
        if c < 0x80: return r, i
def fields(b):
    i, out = 0, []
    while i < len(b):
        k, i = varint(b, i); f, w = k >> 3, k & 7
        if w == 0: v, i = varint(b, i)
        elif w == 1: v = b[i:i+8]; i += 8
        elif w == 5: v = b[i:i+4]; i += 4
        elif w == 2: n, i = varint(b, i); v = b[i:i+n]; i += n
        else: raise Exception(f"wire {w}")
        out.append((f, w, v))
    return out
def get(fs, f): return [v for (g, w, v) in fs if g == f]
def tensor(b):
    fs = fields(b); dims = []
    for (g, w, v) in fs:
        if g == 1:
            if w == 0: dims.append(v)
            else:
                j = 0
                while j < len(v): d, j = varint(v, j); dims.append(d)
    dt = (get(fs, 2) or [0])[0]; name = (get(fs, 8) or [b""])[0].decode()
    raw = (get(fs, 9) or [None])[0]
    if raw is not None:
        fmt = {1: "f", 7: "q", 6: "i", 9: "?"}.get(dt)
        vals = list(struct.unpack(f"<{len(raw)//struct.calcsize(fmt)}{fmt}", raw)) if fmt else raw
    else:
        fd = get(fs, 4); idata = get(fs, 7)
        vals = []
        for v in fd:
            if isinstance(v, bytes): vals += list(struct.unpack(f"<{len(v)//4}f", v))
        for v in idata:
            if isinstance(v, bytes):
                j = 0
                while j < len(v): d, j = varint(v, j); vals.append(d if d < 2**63 else d - 2**64)
            else: vals.append(v if v < 2**63 else v - 2**64)
    return name, dims, dt, vals
def attr(b):
    fs = fields(b); name = get(fs, 1)[0].decode(); r = {}
    for (g, w, v) in fs:
        if g == 2: r = struct.unpack("<f", v)[0]
        elif g == 3: r = v if v < 2**63 else v - 2**64
        elif g == 4: r = v.decode(errors="replace")
        elif g == 5: r = ("tensor",) + tensor(v)[1:3] + (tensor(v)[3][:8],)
        elif g == 6: r = ("graph", v)
        elif g == 8:
            if w == 0: r = (r if isinstance(r, list) else []) + [v if v < 2**63 else v - 2**64]
            else:
                j, L = 0, []
                while j < len(v): d, j = varint(v, j); L.append(d if d < 2**63 else d - 2**64)
                r = L
        elif g == 7:
            r = list(struct.unpack(f"<{len(v)//4}f", v)) if w == 2 else (r if isinstance(r, list) else []) + [struct.unpack("<f", v)[0]]
    return name, r
def graph(b, depth=0, W=None):
    fs = fields(b); pad = "  " * depth
    for t in get(fs, 5):
        n, d, dt, v = tensor(t); W[n] = (d, v); print(f"{pad}W {n} {d} dt{dt}")
    for nb in get(fs, 1):
        nf = fields(nb); ins = [x.decode() for x in get(nf, 1)]; outs = [x.decode() for x in get(nf, 2)]; op = get(nf, 4)[0].decode()
        at = dict(attr(a) for a in get(nf, 5)); sub = {k: v for k, v in at.items() if isinstance(v, tuple) and v[0] == "graph"}
        show = {k: v for k, v in at.items() if k not in sub}
        print(f"{pad}{op} {ins} -> {outs} {show if show else ''}")
        for k, v in sub.items(): print(f"{pad}  [{k}]"); graph(v[1], depth + 2, W)
import os, io, contextlib
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
src = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'src', 'silero_vad', 'data', 'silero_vad.onnx')
dst = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'sokol', 'weights', 'silero_vad16k.bin')
W = {}
with contextlib.redirect_stdout(io.StringIO()): graph(get(fields(open(src, 'rb').read()), 7)[0], 0, W)
order = ['stft.forward_basis_buffer', 'encoder.0.reparam_conv.weight', 'encoder.0.reparam_conv.bias', 'encoder.1.reparam_conv.weight', 'encoder.1.reparam_conv.bias',
         'encoder.2.reparam_conv.weight', 'encoder.2.reparam_conv.bias', 'encoder.3.reparam_conv.weight', 'encoder.3.reparam_conv.bias',
         'decoder.rnn.weight_ih', 'decoder.rnn.weight_hh', 'decoder.rnn.bias_ih', 'decoder.rnn.bias_hh', 'decoder.decoder.2.weight', 'decoder.decoder.2.bias']
with open(dst, 'wb') as o:
    o.write(b'SVAD' + struct.pack('<I', 5)); total = 0
    for k in order:
        d, v = W['16k/' + k]; n = 1
        for x in d: n *= x
        assert len(v) == n, (k, d, len(v)); o.write(struct.pack(f'<{n}f', *v)); total += n
print(f'{os.path.basename(dst)}: {total} floats')
