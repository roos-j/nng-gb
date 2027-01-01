from paths import NNG4, ROOT
import re, json, os, sys
BASE = NNG4 + '/Game/Levels'
WORLDS = ['Tutorial','Addition','Multiplication','Power','Implication','AdvAddition','LessOrEqual','AdvMultiplication','Algorithm']
def strlit(s, i):
    # s[i] == '"'; return (string, end)
    j = i+1; out=''
    while s[j] != '"':
        if s[j] == '\\': out += s[j:j+2]; j += 2
        else: out += s[j]; j += 1
    return out, j+1
def parse(path):
    s = open(path).read()
    d = {'file': os.path.basename(path)}
    m = re.search(r'^Level (\d+)', s, re.M); d['level'] = int(m.group(1))
    m = re.search(r'^Title "([^"]*)"', s, re.M); d['title'] = m.group(1) if m else ''
    for key in ['Introduction', 'Conclusion']:
        m = re.search(r'^'+key+r'\s*\n?\s*"', s, re.M)
        if m: d[key.lower()] = strlit(s, m.end()-1)[0]
    m = re.search(r'^(/--.*?-/\s*)?(TheoremDoc[^\n]*\n)*\s*Statement\s*(.*?):= by\n(.*?)(?=\n(TheoremTab|Conclusion|NewTactic|NewTheorem|LemmaTab|end|/--|DisabledTactic|-- )|\Z)', s, re.S|re.M)
    st = re.search(r'Statement(.*?):= by', s, re.S)
    d['statement'] = ' '.join(st.group(1).split())
    body = s[st.end():]
    endm = re.search(r'\n(?=\S)', body)
    proof = body[:endm.start()] if endm else body
    d['proof_raw'] = proof
    d['hints'] = [strlit(proof, m.start()+m.group(0).index('"'))[0] for m in re.finditer(r'Hint\s*(\([^)]*\))?\s*"', proof)]
    d['newtactic'] = re.findall(r'^New(?:Hidden)?Tactic (.*)$', s, re.M)
    d['newtheorem'] = re.findall(r'^NewTheorem (.*)$', s, re.M)
    d['disabled'] = re.findall(r'^Disabled\w* (.*)$', s, re.M)
    d['tdoc'] = re.findall(r'TheoremDoc ([\w.]+) as', s)
    m = re.search(r'/--(.*?)-/\s*(TheoremDoc[^\n]*\n\s*)*Statement', s, re.S)
    d['statement_doc'] = m.group(1).strip() if m else ''
    m = re.search(r'Statement\s*([\w.]+)', s); d['name'] = m.group(1) if m and not m.group(1).startswith('(') else None
    return d
out = []
for w in WORLDS:
    imps = re.findall(r'import Game\.Levels\.'+w+r'\.(\w+)', open(f'{BASE}/{w}.lean').read())
    wl = open(f'{BASE}/{w}.lean').read()
    m = re.search(r'^Title "([^"]*)"', wl, re.M); wt = m.group(1) if m else w
    m = re.search(r'^Introduction\s*\n?\s*"', wl, re.M); wi = strlit(wl, m.end()-1)[0] if m else ''
    lv = [parse(f'{BASE}/{w}/{f}.lean') for f in imps]
    lv.sort(key=lambda x: x['level'])
    out.append({'world': w, 'title': wt, 'intro': wi, 'levels': lv})
json.dump(out, open(ROOT + '/nng4.json','w'), indent=1)
for w in out:
    print('##', w['world'], w['title'], len(w['levels']))
    for l in w['levels']:
        print(f"  {l['level']:2} {l['title']!r:28} {l['statement'][:90]}")
