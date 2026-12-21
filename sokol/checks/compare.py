#!/usr/bin/env python3
"""One chance per line from a probe (stdin or a file) against sokol/checks/expected_chances.txt (silero_vad.onnx on tests/data/test.wav):
every chance within 0.0005 and every voice decision (above 0.5) the same.  python3 sokol/checks/compare.py [chances.txt]"""
import os, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
want = [float(x) for x in open(os.path.join(ROOT, 'sokol', 'checks', 'expected_chances.txt')).read().split()]
have = [float(x) for x in (open(sys.argv[1]) if len(sys.argv) > 1 else sys.stdin).read().split()]
if len(have) != len(want): sys.exit(f'FAIL: {len(have)} chances, {len(want)} expected')
worst = max(abs(a - b) for a, b in zip(have, want)); differ = sum((a > .5) != (b > .5) for a, b in zip(have, want))
print(f'{len(have)} chances: largest difference {worst:.2e}, {differ} voice decisions differ')
if worst > 5e-4 or differ: sys.exit('FAIL')
print('PASS: the same as silero_vad.onnx')
