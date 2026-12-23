"""The person who lives in each world, and the dog: names, what they say, their pictures (art/people.py).
Writes gb/npcdata.c (bank 8) and gb/dogdata.c (bank 52). After a change run this and gb/build.sh."""
import re
from art.px import tiles_of
import art.people as P
from gen import enc
W, H = 15, 5            # a page of talk, in letters
# name; pitch of the voice; the greeting (pages); small talk, one after the other; once the world is complete
NPC = [
 ('Prof. Zorn', 1500,
  ["Welcome to the Villa Maria! I am Prof. Zorn. Yes, the one with the lemma.", "Here we prove things about numbers. We start from zero.", "Both sides the same? Then say rfl. Off you go!"],
  ["My lemma finds a maximal element. I only wanted a maximal sandwich.", "rw swaps equals for equals. I do it with my socks. Nobody notices.", "Stuck? Press SELECT inside a level. Even I do it."],
  "Splendid! You are now a maximal element of my class."),
 ("Lil' Gauss", 1900,
  ["Hi! I'm Lil' Gauss. I'm seven and a bit.", "Teacher said: add 1 to 100. I said 5050. Now I have the day off.", "You'll want induction. It's like dominoes, but with numbers!"],
  ["First zero, then the next one from the last one. That's all induction is!", "a + b or b + a? Same candy. But you still gotta prove it.", "Wanna race? 1 + 2 + 3 + ... done. I win."],
  "Whoa, you added up everything! Want half my lolly?"),
 ('Miller Napier', 1300,
  ["Mornin'! Miller Napier. I grind grain and products.", "Times is just plus, again and again. Round and round, like my mill.", "One more turn: a * succ b is a * b + a."],
  ["I once carved numbers on rods to multiply. They called them my bones!", "Nine times zero sacks? Still no flour.", "mul_add, add_mul... it all comes out in the grind."],
  "Every product ground nice and fine. Have a bun!"),
 ('Master Seki', 1200,
  ["I am Master Seki. Breathe in. Multiply. Repeat.", "Power is patience: a ^ succ n is a ^ n * a.", "The last level here is famous. It took people 350 years."],
  ["0 ^ 0 = 1. Do not argue. Breathe.", "My students ask for shortcuts. I give them exponents.", "Skip the last level without shame. The medal does not need it."],
  "You have great power. Also great posture."),
 ('Troll Boole', 700,
  ["HALT! Me Troll Boole. This my bridge.", "IF you pay, THEN you pass. You have pay? Then use apply!", "Troll life simple. True. False. Lunch."],
  ["exact: give troll exactly what troll wants.", "intro: you pretend to have it. Troll pretends a lot.", "0 = 1? Then troll is princess. From false comes anything."],
  "You may pass! Troll cry a little. True tears."),
 ('Sir Peano', 1400,
  ["Who goes there? Sir Peano, guard of the numbers!", "I swore by five axioms. One of them says: zero follows nobody.", "a + n = b + n? Strike out n on both sides!"],
  ["No, I do not play the piano. Everyone asks.", "succ is injective: no two knights share a squire.", "a + b = 0? Then both were zero all along. Suspicious fellows."],
  "The fortress is yours. I shall go and polish zero."),
 ('Moony Harriot', 1700,
  ["Shh, the moon is out! I'm Moony Harriot.", "I drew the moon before Galileo did. I just forgot to tell anyone.", "< and > are from my book. And a ≤ b means: b is a plus something."],
  ["To prove a ≤ b, use the missing piece.", "Some stars are bigger, some smaller. One or the other: le_total.", "x ≤ x. Obvious? Try saying it at 4 in the morning."],
  "You reached the top, more or less. No: exactly!"),
 ('Count Cantor', 1000,
  ["Good eeevening. I am Count Cantor. I count.", "One! Two! Infinity! And then an even bigger infinity!", "Keep a proof of a ≠ 0 close to you. Like garlic."],
  ["a * b = 0? Then one of them is zero. I can smell it.", "My castle has infinitely many rooms. All full. But one more always fits.", "I never drink... uncountable things."],
  "Magnificent! I would faint, but I am already dead."),
 ('Ada Loops', 1800,
  ["Ada Loops, chief engineer! Mind the cables.", "Here simp does the boring bits. Machines love boring bits.", "Teach it good rules and it never gets tired."],
  ["I wrote a program before there was a computer to run it. Zero crashes!", "decide just works out the answer. No thinking. Bliss.", "While tired: drink tea. Oh no, an infinite loop..."],
  "All tests pass! Ship it!"),
 ('Chef Bezout', 1600,
  ["Bonjour! Chef Bezout. Today we serve: fair slices!", "a divides b when b = a * c. Equal trays, no crumbs.", "So find the c and use it. Voila!"],
  ["6 cakes and 4 pies? My gcd recipe says: 2 equal boxes.", "1 divides everyone. The perfect guest!", "Everything divides 0. No cake is always fair."],
  "Not a crumb left over. Bravo!"),
 ('Oracle Sophie', 1750,
  ["I am Oracle Sophie. I foresaw you. Twice. It was prime.", "A prime has just two divisors, 1 and itself. Lonely, lovely numbers.", "I once wrote to Gauss as Monsieur LeBlanc. He had no idea."],
  ["p and 2p + 1 both prime? Those p carry my name.", "All the primes on a list? The list is too short. Always.", "The spirits say: above 1, every number has a prime divisor."],
  "I see your future. It is indivisible."),
]
FF, NL = 255, 254
def page(t):
    """wrapped lines; what does not fit goes on a page of its own, from the last sentence on"""
    lines = ['']
    for w in t.split(' '):
        if len(enc(w)) > W: raise SystemExit(f'too long: {w}')
        if lines[-1] and len(enc(lines[-1] + ' ' + w)) > W: lines.append(w)
        else: lines[-1] += (' ' if lines[-1] else '') + w
    if len(lines) > H:
        cut = max((m.end() for m in re.finditer(r'[.!?] ', t)), default=0)
        if not cut: raise SystemExit(f'{len(lines)} lines: {t}')
        return page(t[:cut].strip()) + [FF] + page(t[cut:])
    out = []
    for i, l in enumerate(lines): out += ([NL] if i else []) + list(enc(l))
    return out
def pages(ps):
    out = []
    for i, p in enumerate(ps): out += ([FF] if i else []) + page(p)
    return out + [0]
nums = lambda v: ','.join(map(str, v))
def fig_tiles(c): return [t for r in tiles_of(c) for t in r]
def main():
    with open('gb/npcdata.c', 'w') as f:
        f.write('#pragma bank 8\n/* generated by gen_npcs.py */\n#include "npc.h"\n')
        for i, (nm, pitch, greet, chat, done) in enumerate(NPC):
            assert len(chat) == 3 and len(nm) <= W and all(ord(c) < 128 for c in nm)
            for k, t in enumerate([pages(greet), *[pages([c]) for c in chat], pages([done])]): f.write(f'static const uint8_t t{i}_{k}[] = {{{nums(t)}}};\n')
        f.write('const Npc npcs[11] = {\n' + ''.join(f'    {{"{nm}", {p}, {{{", ".join(f"t{i}_{k}" for k in range(5))}}}}},\n' for i, (nm, p, *_) in enumerate(NPC)) + '};\n')
        f.write('const uint8_t npc_fig[11][128] = {\n')
        for s in P.FIG:
            c = P.fig(s); f.write('{' + ',\n'.join(nums(t) for t in fig_tiles(c) + fig_tiles(P.bob(c))) + '},\n')
        f.write('};\nconst uint8_t npc_face[11][256] = {\n' + ''.join('{' + ',\n'.join(nums(t) for t in fig_tiles(c())) + '},\n' for c in P.FACES) + '};\n')
    with open('gb/dogdata.c', 'w') as f:
        f.write('#pragma bank 52\n/* generated by gen_npcs.py: the dog (down, up, side, sitting; two frames each), then a heart */\n#include <stdint.h>\nconst uint8_t dog_tiles[] = {\n')
        for n in ('down0', 'down1', 'up0', 'up1', 'side0', 'side1', 'sit0', 'sit1'): f.write(',\n'.join(nums(t) for t in fig_tiles(P.fig(P.DOG[n]))) + ',\n')
        f.write(nums(fig_tiles(P.fig(P.HEART))[0]) + '};\n')
if __name__ == '__main__': main()
