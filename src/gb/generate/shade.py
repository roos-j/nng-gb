"""Syntax highlighting of the code in the texts: bit 7 of a letter says that it is grey (src/gb/main.c, view.c show it so, unless the settings say no).
Black are the tactics and the names before a colon; grey is the rest of the code, as in the proof view. What is code? What the original markdown has in
backticks or in a listing; the marks are carried over to the final text, which may have been reworded (overrides.py, split_rw, edits.json),
and whatever is unmistakable (rw [...], names with an underscore)."""
import difflib, re
from src.gb.generate.convert import convert
M = '\ue000'                     # turns code on and off
KEY = set('''rfl rw nth_rewrite induction exact apply intro symm cases use left right tauto have simp simp_add trivial contrapose decide repeat by_cases strong_induction constructor
exfalso norm_num simp_all specialize clear ring claude assumption contradiction obtain rwa xyzzy at with generalizing by theorem macro instance show match fun sorry'''.split())
WORD = re.compile(r'\w+|\s+|[^\w\s]')
def marked(md):
    """the converted text and which of its letters are code"""
    t = convert(re.sub(r'(?<!`)`(?!`)([^`]*)(?<!`)`(?!`)', lambda m: M + m[1] + M, re.sub(r'```(\w*)\n(.*?)```', lambda m: f'```{m[1]}\n{M}{m[2]}{M}```', md, flags=re.S)))
    out, flag, on = [], [], False
    for c in t:
        if c == M: on = not on
        else: out.append(c); flag.append(on)
    return ''.join(out), flag
def flags(md, text):
    """which letters of the final text are code"""
    src, on = marked(md); f = [False] * len(text)
    a, b = [(m.start(), m[0]) for m in WORD.finditer(src)], [(m.start(), m[0]) for m in WORD.finditer(text)]
    norm = lambda w: {'succ': 'S', '37': '7'}.get(w, w)
    def put(p, w, v):
        for k in range(p, p + len(w)): f[k] = v
    for op, i, j, k, l in difflib.SequenceMatcher(None, [norm(w) for _, w in a], [w for _, w in b], autojunk=False).get_opcodes():
        if op == 'equal':
            for (p, w), (q, x) in zip(a[i:j], b[k:l]): put(q, x, on[p])
        elif [w for _, w in a[i:j] if w.strip()] and k < l and all(on[p] for p, w in a[i:j] if w.strip()):          # (blanks alone are no code)
            for q, x in b[k:l]: put(q, x, True)
    for m in re.finditer('§[^§|]*', text): put(m.start(), m[0], True)
    for r in (r'(?:repeat )?(?:rw|rwa|simp|nth_rewrite(?: \d+)?) \[[^\]]*\](?: at (?:h\w*|⊢)(?: ⊢)?)?', r"\b[A-Za-z]\w*_\w+'?"):
        for m in re.finditer(r, text): put(m.start(), m[0], True)
    return f
def grey(text, f):
    """which are grey"""
    g = [False] * len(text)
    for m in re.finditer(r"[^\n|§]+", text):                 # a listing line, or a paragraph
        p = m.start(); end = m.end()
        while p < end:
            if not f[p]: p += 1; continue
            q = p
            while q < end and f[q]: q += 1
            s = text[p:q]; note = s.find(' -- ')
            for w in re.finditer(r"[\w'?]+|\S", s):
                key = w[0] in KEY and not (0 <= note < w.start())
                for k in range(p + w.start(), p + w.end()): g[k] = not key
            n = re.match(r'[\w ]+(?= ?:(?!=))', s)            # h : ..., a b : ℕ
            if n and not s.lstrip().split()[0] in KEY:
                for k in range(p, p + n.end()): g[k] = False
            p = q
    return g
def lone(text, f): return ''.join(c if on else '.' for c, on in zip(text, f))
