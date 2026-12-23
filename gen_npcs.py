"""The person who lives in each world, and the dog: names, what they say, their pictures (art/people.py).
Writes gb/npcdata.c (bank 8) and gb/dogdata.c (bank 52). After a change run this and gb/build.sh."""
from art.px import tiles_of
import art.people as P
from gen import enc
import re
W, H = 15, 5            # a page of talk: letters, lines
PRICE = re.search(r'#define SB_PRICE (\d+)', open('gb/save.h').read())[1]
# name (every talk begins with it); pitch of the voice; three hints about the world; an introduction
NPC = [
 ('Prof. van Zorn', 1420,
  ["If both sides of an equation are identical, rfl proves it.", "Given h: a = b, the tactic rw [h] replaces a by b. It does so throughout the goal.", "Should you be stuck, press SELECT in a level. There you will find a hint."],
  ["Good day, and welcome to the school.", "We shall study the natural numbers: 0, 1, 2 and so on.", "Every statement needs a proof. We accept nothing on trust.", "Please follow the corridor. Each circle is a level."]),
 ('Florence', 1800,
  [["Most proofs here go by induction.", "First zero, then the step from n to succ n."], "add_zero and add_succ say how to add to the right of the plus.", "Prove a lemma once and you can use it in every later level."], None),
 ('Green', 1300,
  ["a * succ b is a * b + a. That is mul_succ.", "Induction works for products as it did for sums.", "The laws of addition help here: add_comm, add_assoc."], None),
 ('Seki', 1200,
  ["a ^ succ n is a ^ n * a. That is pow_succ.", "0 ^ 0 is 1 here. That is pow_zero.", "The last level is Fermat's Last Theorem."],
  ["None of the usual tactics will prove the last one.", "You may need the help of another mind. Not a human one."]),
 ('Boole', 1100,
  ["P -> Q reads: if P then Q. A proof of it takes you from P to Q.", "If the goal is an implication, intro h assumes its left side.", "exact h closes the goal when h is exactly what is asked."], None),
 ('Peano', 1000,
  ["From a + n = b + n you can cancel n: add_right_cancel.", "If a + b = 0 then both of them are 0.", "cases splits a number into zero and a successor."], None),
 ('Harriot', 1700,
  ["a ≤ b means: b = a + c for some c.", "To prove a ≤ b, use c names the c that is missing.", "If a ≤ b is given, cases takes the c out of it."], None),
 ('Newton', 1250,
  ["To cancel a factor you need to know that it is not 0.", "If a * b = 0 then a = 0 or b = 0.", "a ≠ 0 means: a = 0 leads to False."], None),
 ('Ada', 1850,
  ["simp rewrites with a whole list of lemmas until nothing changes.", "decide works out statements about concrete numbers.", "A good set of rules turns a proof into a computation."], None),
 ('Bezout', 1600,
  ["a divides b when b = a * c for some c.", "To show that a divides b, use the c.", "1 divides every number, and every number divides 0."], None),
 ('Hypatia', 1750,
  ["A prime has exactly two divisors: 1 and itself.", "Every number above 1 has a prime divisor.", "2 is the only even prime."], None),
 ('Euler', 1150, ["The road is closed at the moment."], None),
 # the man before the sandbox: not yet; his offer; too few coins; once he is paid
 ('Goedel', 1400,
  [["Behind these clouds is the sandbox.", "It is a full proof checker. You can define and prove what you like there.", "Complete the levels of the game first.", "Then you can push Game Boy Lean to its full potential."],
   ["You have come a long way.", f"I can open the sandbox for you. The price is {PRICE} coins.", "Do you want to pay?"],
   [f"The sandbox costs {PRICE} coins. You do not have enough yet.", "A proof with fewer steps than par earns bonus coins."]],
  ["Thank you. The way is free."]),
]
FF, NL = 255, 254
def page(t):
    """wrapped lines"""
    lines = ['']; words = []
    for w in t.split(' '):
        while len(enc(w)) > W: k = w.rindex('_', 0, W) + 1; words.append(w[:k]); w = w[k:]      # a long name goes on in the next line
        words.append(w)
    for w in words:
        if lines[-1] and len(enc(lines[-1] + ' ' + w)) > W: lines.append(w)
        else: lines[-1] += (' ' if lines[-1] else '') + w
    if len(lines) > H: return None
    assert all(len(enc(l)) <= W for l in lines), t
    out = []
    for i, l in enumerate(lines): out += ([NL] if i else []) + list(enc(l))
    return out
def pages(ps, name=''):
    """a talk: pages, the first one begins with the name; what is too long for a page goes on on the next, if possible from
    a new sentence"""
    todo = list(ps); out = []
    if name: todo[0] = f'{name}: {todo[0]}'
    while todo:
        t = todo.pop(0); p = page(t)
        if p is None:
            cuts = [m.end() for m in re.finditer(r'[.?!:,] ', t) if page(t[:m.end()].strip())]
            stops = [k for k in cuts if t[k - 2] in '.?!']
            if not cuts: raise SystemExit(f'too long: {t}')
            k = (stops or cuts)[-1]; todo.insert(0, t[k:]); p = page(t[:k].strip())
        out += ([FF] if out else []) + p
    return out + [0]
def talk(i, k):
    """what person i says for text k (0-2: hints, 3: the greeting)"""
    nm, _, chat, greet = NPC[i]; t = greet if k == 3 else chat[k]
    return pages(t if type(t) is list else [t], nm)
nums = lambda v: ','.join(map(str, v))
def fig_tiles(c): return [t for r in tiles_of(c) for t in r]
def main():
    with open('gb/npcdata.c', 'w') as f:
        f.write('#pragma bank 8\n/* generated by gen_npcs.py */\n#include "npc.h"\n')
        for i, (nm, pitch, chat, greet) in enumerate(NPC):
            for k, t in [(k, talk(i, k)) for k in [*range(len(chat)), *([3] if greet else [])]]: f.write(f'static const uint8_t t{i}_{k}[] = {{{nums(t)}}};\n')
        f.write('const Npc npcs[13] = {\n' + ''.join(f'    {{"{nm}", {p}, {{{", ".join(f"t{i}_{k}" if k < len(c) or (k == 3 and g) else "0" for k in range(4))}}}}},\n' for i, (nm, p, c, g) in enumerate(NPC)) + '};\n')
        f.write('const uint8_t npc_fig[13][128] = {\n')
        for s in P.FIG:
            c = P.fig(s); f.write('{' + ',\n'.join(nums(t) for t in fig_tiles(c) + fig_tiles(P.bob(c))) + '},\n')
        f.write('};\nconst uint8_t npc_face[14][256] = {\n' + ''.join('{' + ',\n'.join(nums(t) for t in fig_tiles(c())) + '},\n' for c in P.FACES) + '};\n')
    with open('gb/dogdata.c', 'w') as f:
        f.write('#pragma bank 52\n/* generated by gen_npcs.py: the dog (down, up, side, sitting; two frames each), then a heart */\n#include <stdint.h>\nconst uint8_t dog_tiles[] = {\n')
        for n in ('down0', 'down1', 'up0', 'up1', 'side0', 'side1', 'sit0', 'sit1'): f.write(',\n'.join(nums(t) for t in fig_tiles(P.fig(P.DOG[n]))) + ',\n')
        f.write(nums(fig_tiles(P.fig(P.HEART))[0]) + '};\n')
if __name__ == '__main__': main()
