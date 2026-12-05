import base64
t = open('template.html').read()
js = open('/home/claude/ext/binjgb/src/docs/binjgb.js').read()
rom = base64.b64encode(open('/tmp/final.gb','rb').read()).decode()
wasm = base64.b64encode(open('/home/claude/ext/binjgb/src/docs/binjgb.wasm','rb').read()).decode()
assert '</script' not in js
t = t.replace('/*BINJGB*/', js).replace('/*ROM*/', rom).replace('/*WASM*/', wasm)
open('index.html','w').write(t)
print(len(t))
