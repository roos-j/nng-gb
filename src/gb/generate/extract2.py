"""Full extraction: per-level texts, hints with positions, docs."""
from paths import NNG4, ROOT
import re, json, os, glob, sys
BASE = sys.argv[1] if len(sys.argv) > 1 else NNG4 + '/Game'         # (texts.py reads the untouched original with it)
OUT = sys.argv[2] if len(sys.argv) > 2 else ROOT + '/src/reference/engine/nng4full.json'
WORLDS = ['Tutorial','Addition','Multiplication','Power','Implication','AdvAddition','LessOrEqual','AdvMultiplication','Algorithm','Divisibility','Prime']
def strlit(s, i):
    j = i+1; out=''
    while s[j] != '"':
        if s[j] == '\\': out += s[j:j+2]; j += 2
        else: out += s[j]; j += 1
    return out, j+1
def unesc(s): return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': ' '}.get(m.group(1), m.group(1)), s)
docs = {}
for f in glob.glob(BASE+'/**/*.lean', recursive=True):
    if re.search(r'Old|WIP|Level_\d|EvenOdd|WIPPrime|Strong|Hard|FuncProg', f): continue
    s = open(f).read()
    for m in re.finditer(r'/--((?:(?!/--).)*?)-/\s*(TheoremDoc|TacticDoc|DefinitionDoc)\s+([\w.«»]+)(\s+as\s+"([^"]*)")?(\s+in\s+"([^"]*)")?', s, re.S):
        key = (m.group(2), m.group(3).replace('MyNat.','').strip('«»'))
        docs[key[0]+':'+key[1]] = {'text': m.group(1).strip(), 'as': m.group(5), 'tab': m.group(7)}
out = []
for w in WORLDS:
    if not os.path.exists(f'{BASE}/Levels/{w}.lean'): continue
    wl = open(f'{BASE}/Levels/{w}.lean').read()
    imps = re.findall(r'import Game\.Levels\.'+w+r'\.(\w+)', wl)
    m = re.search(r'^Title "([^"]*)"', wl, re.M); wt = m.group(1) if m else w
    m = re.search(r'^Introduction\s*\n?\s*"', wl, re.M); wi = unesc(strlit(wl, m.end()-1)[0]) if m else ''
    lvs = []
    for f in imps:
        s = open(f'{BASE}/Levels/{w}/{f}.lean').read()
        d = {'file': f}
        d['level'] = int(re.search(r'^Level (\d+)', s, re.M).group(1))
        d['title'] = re.search(r'^Title "([^"]*)"', s, re.M).group(1)
        for key in ['Introduction', 'Conclusion']:
            m = re.search(r'^'+key+r'\s*\n?\s*"', s, re.M)
            d[key.lower()] = unesc(strlit(s, m.end()-1)[0]) if m else ''
        st = re.search(r'^Statement(.*?):= by', s, re.S|re.M)
        d['statement'] = ' '.join(st.group(1).split())
        body = s[st.end():]
        endm = re.search(r'\n(?=[A-Za-z/])', body)
        proof = body[:endm.start()] if endm else body
        # sequence of items: hints and tactic lines in order
        items = []; i = 0
        while i < len(proof):
            while i < len(proof) and proof[i] in ' \t\n': i += 1
            if i >= len(proof): break
            if proof[i] == '·' and re.match(r'·\s*Hint', proof[i:]):
                i += 1
                while proof[i] in ' \t': i += 1
            m = re.compile(r'Hint\s*(\((?:[^()]|\([^)]*\))*\))?\s*"').match(proof, i)
            if m:
                txt, j = strlit(proof, m.end()-1)
                items.append(['hint', 'hidden' in (m.group(1) or ''), unesc(txt)]); i = j; continue
            m = re.compile(r'[^\n]*').match(proof, i)
            line = m.group(0).strip(); i = m.end() + 1
            if line and not line.startswith('--'): items.append(['tac', line])
        d['items'] = items
        d['newtactic'] = ' '.join(re.findall(r'^New(?:Hidden)?Tactic (.*)$', s, re.M)).replace('«','').replace('»','').split()
        nt = re.findall(r'^NewTheorem ((?:.|\n  )*)$', s, re.M)
        d['newtheorem'] = [x.replace('MyNat.','') for x in ' '.join(nt).split()]
        d['newdef'] = ' '.join(re.findall(r'^NewDefinition (.*)$', s, re.M)).split()
        d['disabled'] = [x.replace('MyNat.','') for x in ' '.join(re.findall(r'^DisabledTheorem (.*)$', s, re.M)).split()]
        d['disabledtac'] = ' '.join(re.findall(r'^DisabledTactic (.*)$', s, re.M)).split()
        m = re.search(r'^Statement\s+([a-z][\w.]*)\s', s, re.M); d['name'] = m.group(1) if m else None
        if d['name'] in ('If',): d['name'] = None
        lvs.append(d)
    lvs.sort(key=lambda x: x['level'])
    out.append({'world': w, 'title': wt, 'intro': wi, 'levels': lvs})
json.dump({'worlds': out, 'docs': docs}, open(OUT,'w'), indent=1, ensure_ascii=False)
print(sum(len(w['levels']) for w in out), 'levels', len(docs), 'docs')
