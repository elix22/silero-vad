#!/usr/bin/env python3
"""Every DllImport EntryPoint in bindings/csharp/SVad.cs must be exported by the built library.
On the web the bindings call <name>_internal instead, so those must be exported too.
  python3 sokol/checks/exportcheck.py <libsvad.so|.dylib|svad.dll|svad.a>  (uses $NM or nm; dumpbin /exports for a .dll)"""
import os, re, subprocess, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
lib = sys.argv[1]
cs = open(os.path.join(ROOT, 'bindings', 'csharp', 'SVad.cs'), encoding='utf-8').read()
want = sorted(set(re.findall(r'EntryPoint = "(svad_\w+)"', cs)))
if lib.lower().endswith('.dll'):
    out = subprocess.run(['dumpbin', '/exports', lib], capture_output=True, text=True, check=True).stdout
    have = set(re.findall(r'\s(svad_\w+)\s*$', out, re.M))
else:
    args = [os.environ.get('NM', 'nm'), '-g', '--defined-only'] + (['-D'] if lib.endswith('.so') else [])
    out = subprocess.run(args + [lib], capture_output=True, text=True, check=True).stdout
    have = {s.lstrip('_') for s in re.findall(r'\s[TtDdBbRrSs]\s+(_?svad_\w+)$', out, re.M)}
missing = [w for w in want if w not in have]
print(f'{len(want)} entry points, {len(have)} svad exports in {os.path.basename(lib)}')
for m in missing[:40]:
    print('  MISSING', m)
if missing:
    sys.exit(f'FAIL: {len(missing)} entry point(s) not exported')
print('PASS: every entry point is exported')
