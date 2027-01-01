from paths import ROOT
import json, sys
d = json.load(open(ROOT + '/nng4full.json'))
w = [x for x in d['worlds'] if x['world'] == sys.argv[1]][0]
lv = sys.argv[2:] 
if not lv: print('WORLD INTRO:', w['intro'])
for l in w['levels']:
    if lv and str(l['level']) not in lv: continue
    print(f"\n######## L{l['level']} {l['title']} | {l['statement']} | name={l['name']} tac={l['newtactic']} thm={l['newtheorem']} dis={l['disabled']}")
    print('INTRO:', l['introduction'])
    for it in l['items']:
        if it[0] == 'tac': print('  >>', it[1])
        else: print('  HINT' + ('(hidden)' if it[1] else '') + ':', it[2].replace('\n', ' '))
    print('CONCL:', l['conclusion'])
