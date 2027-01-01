"""Cases with something changed at random: a word left out, doubled, exchanged for one of another case, two lines exchanged, a line of another case put in.
python3 -m tests.fuzz.lean.mutate SEED N > cases"""
import sys, os, random, re
D = os.path.dirname(os.path.abspath(__file__)); R = random.Random(int(sys.argv[1]))
C = [c for c in open(D + '/cases.txt').read().strip('\n').split('\n%%\n') if ' := ' in c and len(c) < 400]
words = lambda c: re.findall(r"[\w.']+|\s+|[^\w\s]", c)
def change(c):
    k = R.randrange(6); w = words(c); L = c.split('\n')
    i = [j for j, x in enumerate(w) if x.strip()]
    if k == 0: del w[R.choice(i)]
    elif k == 1: j = R.choice(i); w.insert(j, w[j] + ' ')
    elif k == 2: w[R.choice(i)] = R.choice([x for x in words(R.choice(C)) if x.strip()])
    elif k == 3: a, b = R.choice(i), R.choice(i); w[a], w[b] = w[b], w[a]
    elif len(L) > 2 and k == 4: a, b = R.randrange(1, len(L)), R.randrange(1, len(L)); L[a], L[b] = L[b], L[a]; return '\n'.join(L)
    else:
        T = [l for l in R.choice(C).split('\n')[1:] if l.startswith('  ')] or ['  rfl']; L.insert(R.randrange(1, len(L) + 1), R.choice(T)); return '\n'.join(L)
    return ''.join(w)
seen = set(C); out = []
while len(out) < int(sys.argv[2]):
    c = change(R.choice(C))
    if R.random() < .3: c = change(c)
    if c not in seen and c.strip() and '\n%%' not in c: seen.add(c); out.append(c)
print('\n%%\n'.join(out))
