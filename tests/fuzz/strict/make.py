"""An emulator that reports what a real Game Boy would do wrong without a word: make.py DIR copies the installed PyBoy (which has its .py and .pxd files with it) to DIR/pyboy,
adds the checks and compiles it (Cython 3.3.0, about four minutes). Then PYTHONPATH=DIR python3 -m tests.gb_... runs any test with it; what was found is in /tmp/san/PID, and
report.py puts names to the addresses.
Kinds: 1, 2 cartridge RAM read or written while it is off, 3 a write to ROM that is no bank register, 4, 5 video memory in mode 3, 6 sprite memory while it is blocked,
7 a byte of the stack that nobody has written since it was freed (harmless where it is `pop hl; push bc`: that is how SDCC makes room), 8 echo RAM."""
import ast, os, re, shutil, subprocess, sys
import pyboy
D = sys.argv[1]; HERE = os.path.dirname(os.path.abspath(__file__)); os.makedirs(D)
shutil.copytree(os.path.dirname(pyboy.__file__), D + '/pyboy'); os.chdir(D)
src = []
for d, _, fs in os.walk('pyboy'):
    for f in fs:
        p = os.path.join(d, f)
        if f.endswith('.pxd') and os.path.exists(p[:-4] + '.py') and os.path.exists(p[:-4] + '.c'): src.append(p[:-4] + '.py')
src.append('pyboy/logging/logging.pyx')
for d, _, fs in os.walk('pyboy'):
    for f in fs:
        if f.endswith(('.so', '.c')): os.unlink(os.path.join(d, f))
subprocess.check_call(['patch', '-p1', '-i', HERE + '/checks.patch'])
open('setup.py', 'w').write(f'''from setuptools import setup, Extension
from Cython.Build import cythonize
import numpy, os
setup(ext_modules=cythonize([Extension(os.path.splitext(p)[0].replace('/', '.'), [p], extra_compile_args=['-O2', '-w'], include_dirs=[numpy.get_include()]) for p in {src!r}], nthreads=2,
    compiler_directives=dict(boundscheck=False, cdivision=True, cdivision_warnings=False, infer_types=True, initializedcheck=False, nonecheck=False, overflowcheck=False, wraparound=False, legacy_implicit_noexcept=True, language_level=3)))
''')
while True:                      # log lines that this Cython does not take are left out
    r = subprocess.run([sys.executable, 'setup.py', 'build_ext', '--inplace', '-j2'], capture_output=True, text=True); out = r.stdout + r.stderr
    bad = sorted(set(re.findall(r'^(pyboy/\S+\.py):(\d+):\d+: Python object cannot', out, re.M)), key=lambda x: (x[0], -int(x[1])))
    if not bad: break
    for f, l in bad:
        s = open(f).read(); l = int(l); c = [x for x in ast.walk(ast.parse(s)) if isinstance(x, ast.Expr) and x.lineno <= l <= x.end_lineno]
        if not c: continue
        x = max(c, key=lambda x: x.lineno); q = s.split('\n'); q[x.lineno - 1:x.end_lineno] = [' ' * x.col_offset + 'pass'] + [''] * (x.end_lineno - x.lineno); open(f, 'w').write('\n'.join(q))
print('ok' if r.returncode == 0 else out[-2000:])
