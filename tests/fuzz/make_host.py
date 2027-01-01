"""Builds host binaries of the shop tactics from src/gb/shop.c (for fuzz_norm.py / fuzz_ring.py)."""
import os, subprocess
here = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(here, '..', '..', 'src', 'gb', 'shop.c')).read()
code = s[s.index("/* value of a closed term"):s.index("/* ------------------------------------------------------------ step log */")]
pre = open(os.path.join(here, 'stubs.h')).read()
for name, main in (('norm', 'main_norm.c.in'), ('ring', 'main_ring.c.in')):
    src = os.path.join('/tmp', 'shop_' + name + '.c')
    open(src, 'w').write(pre + code + open(os.path.join(here, main)).read())
    subprocess.run(['gcc', '-O1', '-o', '/tmp/shop_' + name, src], check=True)
print('built /tmp/shop_norm and /tmp/shop_ring')
