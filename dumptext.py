import json, sys, re
sys.path.insert(0, '/home/claude/nng2')
from convert import convert
from replay import LEVELS, WORLDS, run_level
SRC = json.load(open('/home/claude/nng2/nng4full.json'))
def texts():
    out = {}
    g = open('/home/claude/ext/nng4/src/Game.lean').read()
    m = re.search(r'^Introduction\s*\n?\s*"(.*?)"\s*\n\s*Info', g, re.S | re.M)
    out['GAME'] = convert(m.group(1).replace('\\"', '"'))
    for wi, w in enumerate(SRC['worlds']):
        out[f'W{wi}'] = convert(w['intro'])
    for i, l in enumerate(LEVELS):
        out[f'L{i}I'] = convert(l['src']['introduction'])
        out[f'L{i}C'] = convert(l['src']['conclusion'])
        k = 0
        for it in l['src']['items']:
            if it[0] == 'hint':
                out[f'L{i}H{k}'] = ('(hidden) ' if it[1] else '') + convert(it[2]); k += 1
    for key, d in SRC['docs'].items():
        out['D:' + key] = convert(d['text'])
    return out
if __name__ == '__main__':
    T = texts()
    json.dump(T, open('texts_auto.json', 'w'), ensure_ascii=False, indent=0)
    sel = sys.argv[1] if len(sys.argv) > 1 else ''
    for k, v in T.items():
        if re.match(sel, k): print(f'[{k}] {v}\n')
    print(sum(len(v) for v in T.values()), 'chars', file=sys.stderr)
