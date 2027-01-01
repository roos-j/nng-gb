"""The page to play the game in a browser: docs/index.html, from template.html, the ROM (gb/nng4.gb) and the emulator binjgb. Everything is in the one file."""
import sys, os, base64; sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); from paths import ROOT, BINJGB
W = ROOT + '/web/'; b64 = lambda p: base64.b64encode(open(p, 'rb').read()).decode(); text = lambda p: open(p, encoding='utf-8').read()
face = lambda name, weight, f: f"@font-face{{font-family:'{name}';font-weight:{weight};src:url(data:font/woff2;base64,{b64(W + 'fonts/' + f)}) format('woff2')}}"
js = text(BINJGB + '/docs/binjgb.js'); assert '</script' not in js
notices = '\n'.join(f'\n==== {n} ====\n' + text(W + f'licenses/{f}.txt').strip() for n, f in (('binjgb', 'binjgb'), ('Silkscreen', 'silkscreen'), ('Space Grotesk', 'space-grotesk'))); assert '-->' not in notices
t = text(W + 'template.html')
for k, v in (('/*NOTICES*/', notices), ('/*FONTS*/', '\n'.join((face('Silkscreen', 400, 'silkscreen-latin-400-normal.woff2'), face('Space Grotesk', 400, 'space-grotesk-latin-400-normal.woff2'), face('Space Grotesk', 600, 'space-grotesk-latin-600-normal.woff2')))),
             ('/*BINJGB*/', js), ('/*ROM*/', b64(ROOT + '/gb/nng4.gb')), ('/*WASM*/', b64(BINJGB + '/docs/binjgb.wasm'))):
    assert t.count(k) == 1, k; t = t.replace(k, v)
os.makedirs(ROOT + '/docs', exist_ok=True); open(ROOT + '/docs/index.html', 'w', encoding='utf-8').write(t); print('docs/index.html', len(t))
