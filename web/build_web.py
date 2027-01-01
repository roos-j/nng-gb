"""The page to play the game in a browser: docs/index.html, from template.html, the ROM (src/gb/nng4.gb) and the emulator binjgb. Everything is in the one file.
And the page of the trailer: docs/trailer.html, from trailer.html; its still is from python3 -m trailer.make stills, the film comes from the workflow."""
import sys, os, base64; from paths import ROOT, BINJGB
W = ROOT + '/web/'; b64 = lambda p: base64.b64encode(open(p, 'rb').read()).decode(); text = lambda p: open(p, encoding='utf-8').read()
face = lambda name, weight, f: f"@font-face{{font-family:'{name}';font-weight:{weight};src:url(data:font/woff2;base64,{b64(W + 'fonts/' + f)}) format('woff2')}}"
js = text(BINJGB + '/docs/binjgb.js'); assert '</script' not in js
NOTES = {n: f'\n==== {n} ====\n' + text(W + f'licenses/{f}.txt').strip() for n, f in (('binjgb', 'binjgb'), ('Silkscreen', 'silkscreen'), ('Space Grotesk', 'space-grotesk'))}; assert '-->' not in ''.join(NOTES.values())
FONTS = '\n'.join((face('Silkscreen', 400, 'silkscreen-latin-400-normal.woff2'), face('Space Grotesk', 400, 'space-grotesk-latin-400-normal.woff2'), face('Space Grotesk', 600, 'space-grotesk-latin-600-normal.woff2')))
def page(src, out, **parts):
    t = text(W + src)
    for k, v in parts.items(): k = f'/*{k}*/'; assert t.count(k) == 1, k; t = t.replace(k, v)
    os.makedirs(ROOT + '/docs', exist_ok=True); open(ROOT + '/docs/' + out, 'w', encoding='utf-8').write(t); print('docs/' + out, len(t))
page('template.html', 'index.html', NOTICES='\n'.join(NOTES.values()), FONTS=FONTS, BINJGB=js, ROM=b64(ROOT + '/src/gb/nng4.gb'), WASM=b64(BINJGB + '/docs/binjgb.wasm'))
page('trailer.html', 'trailer.html', NOTICES='\n'.join(v for n, v in NOTES.items() if n != 'binjgb'), FONTS=FONTS)
