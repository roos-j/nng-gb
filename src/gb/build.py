"""Builds the ROM, src/gb/nng4.gb. Needs Python 3.8 and GBDK-2020, nothing else; the same on Windows, Linux and macOS.
python3 src/gb/build.py              build (only what changed is compiled)
python3 src/gb/build.py --get-gbdk   download GBDK-2020 into ext/gbdk first, if it is not there
python3 src/gb/build.py --release    the next build number, a build, and the ROM as nng-gb-build-N.gb at the top of the repository
-j N: compile N files at a time; -v: show the compiler's warnings
GBDK is looked for in GBDK_HOME (its folder, the one with bin), in ext/gbdk, and on the PATH."""
import argparse, glob, hashlib, io, os, platform, re, shutil, subprocess, sys, tarfile, urllib.request, zipfile
from concurrent.futures import ThreadPoolExecutor, as_completed
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE)); EXT = os.path.join(ROOT, 'ext')
VERSION = '4.3.0'
URL = f'https://github.com/gbdk-2020/gbdk-2020/releases/download/{VERSION}/'
ARCHIVES = {    # system: file, SHA-256
    'windows': ('gbdk-win64.zip', 'e95b63f9ad86dfd275c3fc7d96678b4934e75c8ecccc36d3e3be84f5d59b50de'),
    'linux': ('gbdk-linux64.tar.gz', '5032e4e4edcef3f0ed232c895bbd211973963329304ff2c030ea34d0b2d964a4'),
    'mac-arm': ('gbdk-macos-arm64.tar.gz', 'd8300880ef65e291b226db6c82e116f669aff294f1bea506c41729e8cc86a1f6'),
    'mac-intel': ('gbdk-macos.tar.gz', 'c796089c03f64153cf67c49568416ce05ac1865d2eac59ae4c58445b974eb619')}
# What is linked, a pattern stands for its files in alphabetical order. The order matters for the RAM: the data of what is linked between main.c and sb_mem.c lies under the
# stack of the sandbox (sb_enter.c). What the sandbox uses itself (rows.c, view.c: flush) comes after that. sbd_*.c come before the code that shares their banks: the nodes
# are read from the beginning of a bank
SOURCES = '''
start.c common.c player.c text.c util.c msgs.c generated/data.c generated/font.c main.c builder.c engine.c elab.c draft.c simp.c house.c screens.c shop.c convert.c results.c
generated/digits.c world.c worldtab.c generated/maptab.c reveal.c generated/movetab.c npc.c generated/npcdata.c generated/npclines.c generated/sayings.c generated/sayings2.c
generated/dogdata.c generated/hero.c generated/maps_[0-9]*.c generated/music.c files.c gfxload.c title.c sweep.c generated/titledata.c generated/titlecode.c generated/filedata.c
page.c hints.c generated/vwf.c generated/vwf6.c menu.c rooms.c finale.c generated/finaledata.c generated/finalefont.c generated/finaletext.c generated/roomdata.c
generated/medals.c generated/text[0-9]*.c generated/textidx.c generated/hintdata.c generated/data9.c generated/sbd_*.c sb/sb_mem.c rows.c face.c sb/sb_uimem.c sb/sb_enter.c
sb/sb_core.c sb/sb_tc.c sb/sb_decl.c sb/sb_ind.c sb/sb_parse.c generated/sbtok.c sb/sb_meta.c sb/sb_out.c sb/sb_elab.c sb/sb_tac.c sb/sb_auto.c sb/sb_auto2.c sb/sb_simp.c
sb/sb_tac2.c sb/sb_cases.c sb/sb_rw.c sb/sb_match.c sb/sb_aux.c sb/sb_cmd.c sb/sb_big.c sb/sb_ui.c sb/sb_ui2.c sb/sb_doc.c view.c generated/sbfiles*.c generated/sbenv.c'''.split()

def here(*names): return os.path.join(HERE, *names)
def read(path):
    with open(path, 'rb') as f: return f.read()
def remove(*paths):
    for p in paths:
        if os.path.exists(p): os.remove(p)
def files(pattern):
    """the files of a pattern, relative to this folder and with / on every system"""
    return sorted(os.path.relpath(p, HERE).replace(os.sep, '/') for p in glob.glob(os.path.join(glob.escape(HERE), pattern)))

# ------------------------------------------------------------ GBDK
def get_gbdk():
    target = os.path.join(EXT, 'gbdk')
    if os.path.isdir(target): return
    system, arm = platform.system(), platform.machine().lower() in ('arm64', 'aarch64')
    key = {'Windows': 'windows', 'Linux': None if arm else 'linux', 'Darwin': 'mac-arm' if arm else 'mac-intel'}.get(system)
    if not key: sys.exit(f'There is no ready-made GBDK for {system} {platform.machine()}: build it yourself and set GBDK_HOME to its folder')
    name, digest = ARCHIVES[key]; print(f'downloading {URL}{name}', flush=True)
    try:
        with urllib.request.urlopen(URL + name, timeout=60) as r: data = r.read()
    except OSError as e: sys.exit(f'The download failed ({e}). Unpack it yourself, so that there is a folder {target} with bin in it')
    if hashlib.sha256(data).hexdigest() != digest: sys.exit(f'{name} is not the file that was expected (wrong SHA-256), nothing is installed')
    part = os.path.join(EXT, 'gbdk.part'); shutil.rmtree(part, ignore_errors=True); os.makedirs(part)
    if name.endswith('.zip'):
        with zipfile.ZipFile(io.BytesIO(data)) as z: z.extractall(part)
    else:
        with tarfile.open(fileobj=io.BytesIO(data)) as t: t.extractall(part, **({'filter': 'data'} if hasattr(tarfile, 'data_filter') else {}))
    os.rename(os.path.join(part, 'gbdk'), target); os.rmdir(part); print('GBDK is in', target)

def find_lcc():
    places = [os.path.join(EXT, 'gbdk', 'bin')]
    if os.environ.get('GBDK_HOME'): places = [os.path.join(os.environ['GBDK_HOME'], 'bin')]        # who sets it means it
    lcc = next(filter(None, (shutil.which('lcc', path=p) for p in places)), None)
    if not lcc and os.environ.get('GBDK_HOME'): sys.exit(f'There is no lcc in {places[0]}: GBDK_HOME must be the folder of GBDK-2020 that has bin in it')
    lcc = lcc or shutil.which('lcc')
    if not lcc: sys.exit('GBDK-2020 is missing. Run this again with --get-gbdk to download it, or set GBDK_HOME, or put its bin folder on the PATH')
    lcc = os.path.abspath(lcc); header = os.path.join(os.path.dirname(os.path.dirname(lcc)), 'include', 'gbdk', 'version.h')
    found = re.search(rb'__GBDK_VERSION\s+(\d+)', read(header)) if os.path.exists(header) else None
    if not found or found.group(1).decode() != VERSION.replace('.', ''): print(f'Note: {lcc} is not GBDK {VERSION}; the banks are so full that another version may not fit')
    return lcc

# ------------------------------------------------------------ the build
def run(args): return subprocess.run(args, cwd=HERE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding='utf-8', errors='replace')

def overflows(text):
    """the banks that are too full, from the linker's map (romusage does not always notice)"""
    bad = [(m[1], int(m[2], 16)) for m in re.finditer(r'^(_CODE_\d+)\s+\w+\s+(\w+)', text, re.M) if int(m[2], 16) > 0x4000]
    # the areas of bank 0 lie behind each other and must end before 0x4000
    for m in re.finditer(r'^(_CODE|_HOME|_BASE|_INITIALIZER|_GSINIT|_GSFINAL)\s+(\w+)\s+(\w+) =', text, re.M):
        start, size = int(m[2], 16), int(m[3], 16)
        if size and start < 0x4010 and start + size > 0x4000: bad.append((m[1], start + size))
    return bad

def build(lcc, jobs, verbose):
    number = read(here('BUILD')).decode().strip(); rom = here('nng4.gb'); remove(rom); os.makedirs(here('obj'), exist_ok=True)
    sources = []
    for p in SOURCES:
        found = files(p) if '*' in p else [p]
        if not found or not os.path.exists(here(found[0])): sys.exit(f'missing: src/gb/{p}')
        sources += found
    # obj/ keeps the objects under a hash of source, headers and, where it is used, the number
    headers = hashlib.md5(b''.join(read(here(h)) for p in ('*.h', 'sb/*.h', 'generated/*.h') for h in files(p))); objects, todo = [], []
    for f in sources:
        text = read(here(f)); h = headers.copy(); h.update(lcc.encode()); h.update(number.encode() if b'BUILD_NO' in text else b''); h.update(text)
        stem = 'obj/' + f[:-2].replace('/', '_'); o = f'{stem}.{h.hexdigest()[:10]}.o'; objects.append(o)
        if not os.path.exists(here(o)): remove(*(here(x) for x in files(stem + '.*'))); todo.append((f, o))
    def compile_one(job): return job, run([lcc, '-I.', '-Isb', '-Igenerated', f'-DBUILD_NO={number}', '-c', '-o', job[1], job[0]])
    failed, warnings = [], 0
    if todo: print(f'build {number}: compiling {len(todo)} of {len(sources)} files, {jobs} at a time', flush=True)
    with ThreadPoolExecutor(jobs) as pool:
        for n, done in enumerate(as_completed([pool.submit(compile_one, j) for j in todo]), 1):
            (f, o), r = done.result(); warnings += len(re.findall(r'\bwarning\b', r.stdout)); bad = r.returncode or not os.path.exists(here(o))
            if bad: failed.append(f); remove(here(o))
            if bad or verbose and r.stdout: print(r.stdout.rstrip(), flush=True)
            if n % 25 == 0 or n == len(todo): print(f'  {n} of {len(todo)}', flush=True)
    if failed: print('COMPILE FAILED:', ' '.join(failed)); return False
    if warnings and not verbose: print(f'{warnings} warnings, shown with -v (only for files that are compiled)')
    # lcc on Windows hands its arguments on as one string, in which a name with a space needs quotes of its own
    title = '"NNG4 GB"' if os.name == 'nt' else 'NNG4 GB'
    r = run([lcc, f'-DBUILD_NO={number}', '-Wa-l', '-Wm-yt0x1B', '-Wm-ya16', '-Wm-yo64', '-Wm-yn' + title, '-Wl-m', '-o', 'nng4.gb'] + objects)
    if r.stdout.strip(): print(r.stdout.rstrip())
    if r.returncode or not os.path.exists(rom): remove(rom); print('BUILD FAILED (no ROM)'); return False
    usage = shutil.which('romusage', path=os.path.dirname(lcc))
    if usage: print('\n'.join(run([usage, 'nng4.gb', '-g']).stdout.split('\n')[:14]))
    bad = overflows(read(here('nng4.map')).decode('utf-8', 'replace'))
    for b, n in bad: print('BANK OVERFLOW:', b, n)
    if not bad: print(f'build {number}: src/gb/nng4.gb, SHA-256 {hashlib.sha256(read(rom)).hexdigest()}')
    return not bad

def release(*how):
    old = read(here('BUILD')); n = int(old) + 1; ok = False
    try:
        with open(here('BUILD'), 'w', newline='\n') as f: f.write(f'{n}\n')
        ok = build(*how)
    finally:
        if not ok:
            with open(here('BUILD'), 'wb') as f: f.write(old)
    if not ok: print(f'build {n} FAILED, the number stays {n - 1}'); return False
    remove(*glob.glob(os.path.join(glob.escape(ROOT), 'nng-gb-build-*.gb'))); shutil.copyfile(here('nng4.gb'), os.path.join(ROOT, f'nng-gb-build-{n}.gb'))
    print(f'build {n}: nng-gb-build-{n}.gb'); return True

if __name__ == '__main__':
    sys.stdout.reconfigure(errors='replace')
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter, usage='%(prog)s [--get-gbdk] [--release] [-j N] [-v]')
    a.add_argument('--get-gbdk', action='store_true', help=argparse.SUPPRESS); a.add_argument('--release', action='store_true', help=argparse.SUPPRESS)
    a.add_argument('-j', type=int, default=max(2, (os.cpu_count() or 2) - 2), help=argparse.SUPPRESS); a.add_argument('-v', action='store_true', help=argparse.SUPPRESS); a = a.parse_args()
    if a.j < 1: sys.exit('-j needs a number from 1 on')
    if a.get_gbdk: get_gbdk()
    sys.exit(0 if (release if a.release else build)(find_lcc(), a.j, a.v) else 1)
