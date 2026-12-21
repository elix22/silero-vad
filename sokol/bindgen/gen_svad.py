#!/usr/bin/env python3
"""Generate the svad C# bindings (bindings/csharp/SVad.cs) from sokol/include/svad.h.

gen_csharp.py / gen_ir.py / gen_util.py are copies of the PUBLIC Sokol.NET generator (Sokol.NET/bindgen). Everything
svad-specific lives in this file, so a newer copy of those three can be dropped in unchanged.
Run: scripts/generate-bindings.sh (needs python3 + clang)."""
import os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
os.chdir(HERE)
sys.path.insert(0, HERE)
import gen_csharp

gen_csharp.module_names['svad_'] = 'SVad'
gen_csharp.library_names['svad_'] = 'svad'
gen_csharp.c_source_paths['svad_'] = 'c/svad.c'
gen_csharp.output_dirs['svad_'] = os.path.join(ROOT, 'bindings', 'csharp')
gen_csharp.extra_include_dirs['svad_'] = [os.path.join(ROOT, 'sokol', 'include')]

# The weights and a stream are opaque handles: IntPtr. The weights' bytes: a pointer (pinned by the caller).
_orig_arg = gen_csharp.as_csharp_arg_type
def _arg(arg_prefix, arg_type, prefix):
    pre = '' if arg_prefix is None else arg_prefix
    if re.match(r'^(const )?svad(_model)? \*$', arg_type) or arg_type == 'const void *':
        return f'IntPtr{pre}'
    return _orig_arg(arg_prefix, arg_type, prefix)
gen_csharp.as_csharp_arg_type = _arg

gen_csharp.prepare()
gen_csharp.web_wrapper_struct_return_functions = {}
gen_csharp.gen(os.path.join(ROOT, 'sokol', 'include', 'svad.h'), 'svad_', [])
if gen_csharp.web_wrapper_struct_return_functions:
    sys.exit('a function returns a struct by value: the web needs wrappers (see ext/box3d gen_box3d.py)')
p = os.path.join(ROOT, 'bindings', 'csharp', 'SVad.cs'); cs = open(p).read()
bad = cs.count('// FIXME') + cs.count('???') + len(re.findall(r'static extern [^;]*\b(bool|string)\b', cs))
print(f'SVad.cs: {cs.count("DllImport(")} imports, {bad} FIXME/???/bool/string')
sys.exit(1 if bad else 0)
