"""Mechanical conversion of NNG4 markdown/LaTeX text into Game Boy plain text.
Paragraph break = '|', forced line break = '\n'. No content is added."""
import re
LEAN = '§'            # begins a line of real Lean code; its spaces count

def latex(s):
    s = re.sub(r'\\operatorname\{(\w+)\}', r'\1', s)
    s = re.sub(r'\\mathrm\{(\w+)\}', r'\1', s)
    s = re.sub(r'\\text\{([^}]*)\}', r'\1', s)
    rep = [(r'\implies', '⇒'), (r'\Rightarrow', '⇒'), (r'\iff', '↔'), (r'\not =', '≠'), (r'\not=', '≠'),
           (r'\neq', '≠'), (r'\ne', '≠'), (r'\leq', '≤'), (r'\le', '≤'), (r'\geq', '≥'), (r'\ge', '≥'),
           (r'\times', '×'), (r'\cdot', '·'), (r'\mathbb{N}', 'ℕ'), (r'\N', 'ℕ'), (r'\forall', '∀'),
           (r'\exists', '∃'), (r'\in', '∈'), (r'\lor', '∨'), (r'\land', '∧'), (r'\to', '→'),
           (r'\neg', '¬'), (r'\ldots', '...'), (r'\dots', '...'), (r'\,', ' '), (r'\;', ' '), (r'\ ', ' ')]
    for a, b in rep: s = s.replace(a, b)
    s = re.sub(r'\^\{([^}]*)\}', lambda m: '^' + (m.group(1) if len(m.group(1)) == 1 else '(' + m.group(1) + ')'), s)
    s = re.sub(r'_\{([^}]*)\}', r'_\1', s)
    s = s.replace('{', '').replace('}', '').replace('\\', '')
    return s

def convert(md):
    s = md.replace('\r', '')
    # code blocks
    def code(m):
        lines = [l.rstrip().replace('|', '¦') for l in m.group(1).strip('\n').split('\n')]
        if re.search(r'^(macro|instance) | -- ', m.group(1), re.M):      # real Lean, not steps of this game: its lines are marked and set small
            return '\n@@CODE@@' + ''.join(LEAN + l.replace('`', '‵') for l in lines) + '@@ENDCODE@@\n'
        return '\n@@CODE@@' + '\n'.join(lines) + '@@ENDCODE@@\n'
    s = re.sub(r'```\w*\n(.*?)```', code, s, flags=re.S)
    s = re.sub(r'\$\$(.*?)\$\$', lambda m: latex(m.group(1)).strip(), s, flags=re.S)
    s = re.sub(r'\$(.*?)\$', lambda m: latex(m.group(1)), s, flags=re.S)
    s = re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', s)          # links
    s = s.replace('*)', '\x02)')
    s = re.sub(r'\*\*(.*?)\*\*', r'\1', s, flags=re.S)
    s = re.sub(r'(?<![\w*])\*(?!\s)(.*?)(?<!\s)\*(?![\w*])', r'\1', s, flags=re.S)
    s = s.replace('`', '').replace('\x02', '*')
    s = s.replace('\\l', '').replace('\\', '')
    # paragraphs
    paras = re.split(r'\n\s*\n', s.strip())
    out = []
    for p in paras:
        if '@@CODE@@' in p:
            p = p.replace('@@CODE@@', '').replace('@@ENDCODE@@', '')
            out.append('\n'.join(l for l in p.strip('\n').split('\n')))
            continue
        lines = [l.strip() for l in p.split('\n')]
        buf = []
        for l in lines:
            if re.match(r'^#+\s', l):
                buf.append('\n' + re.sub(r'^#+\s*', '', l) + '\n')
            elif re.match(r'^[*-]\s', l):
                buf.append('\n- ' + l[2:].strip())
            elif re.match(r'^\d+\.\s', l):
                buf.append('\n' + l)
            else:
                buf.append(l)
        t = ' '.join(buf)
        t = re.sub(r' *\n *', '\n', t).strip('\n ')
        t = re.sub(r'  +', ' ', t)
        out.append(t)
    return '|'.join(x for x in out if x.strip())
