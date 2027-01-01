"""The people of the game: who they are and what they say. gen_npcs.py turns this into src/gb/generated/npcdata.c and src/gb/generated/npclines.c.
Each has a voice of their own, in whole sentences. They hint and do not lecture, and never repeat what the level says; what they
teach must stay correct."""
from paths import ROOT
import re
_sv = open(ROOT + '/src/gb/save.h').read()
SANDBOX = re.search(r'#define SB_PRICE (\d+)', _sv)[1]
HINT = '##'          # the price depends on how many hints one has bought in the level: npc_offer() puts it in
# name; pitch of the voice; three talks about the world (a list: several pages); a special talk or None; once the world is complete
NPC = [
 # the school. Courteous, patient, competent
 ("Prof. Zorn", 1420,
  ["If both sides look the same, rfl will prove it.",
   "rw lets you rewrite an expression using a known equation.",
   "Should you get stuck, press SELECT. I am never far away."],
  None,
  "Lean is a bit like a pedantic uncle who always wants to know all the details."),
 # the hospital. Warm, thoughtful, sees the pattern behind things
 ('Dr. Rieux', 1700,
  ["If you know how to treat zero, and the successor of a number, then you're good. That's induction.",
   "Did you know you can press START to access the menu?",
   "All your tactics and theorems are stored in the library!"], None,
  "I study how everything is connected, and then how the connections are connected."),
 # the mill. Slow, rustic
 ('Der Müller', 1250,
  ["Induction is a real work horse, you'll find it useful here too.",
   "Have you met Herr K.? I wonder what that is all about!",
   "If you do well here, maybe you'll one day make it all the way to the temple of primes!"], None,
  "I built an oven, not for bread, but for making ovens."),
 # the dojo. Serene, until the enthusiasm breaks through
 ('Sensei', 1200,
  ["People get so worried about 0 ^ 0. We just say it is 1 and get on with it. It's called a junk value.",
   "Mathematical correctness deserves better than peer review.",
   "Mathematics without formal verification is like a house without a foundation."],
  ["Ah, this one! People have been working on teaching it to a computer for years.", "One day 13 million lines of Lean showed up, and it compiled!", "What a time to be alive. You might want to ask Alfons."],
  "What a brave new world awaits us! Go have some fun with it."),
 # his palace. A nobleman, host and never servant; gracious, a little amused, impeccably logical
 ('The Count', 1100,
  ["From falsehood, anything follows. Except good manners.",
   "Modus ponens. Everything sounds better in Latin.",
   "Fools speak with confidence. I often hope the converse fails."], None,
  "Go on to greater challenges, master of implications."),
 # the castle. A generous king who builds for others
 ('Lionheart', 1000,
  ["Stand firm and apply induction, dear friend.",
   "Once more unto the proof. A true knight never says sorry.",
   "By simp, or by apply, we shall prevail!"], None,
  "I built this castle with tools made in the castle itself."),
 # the observatory. Gentle, majestic, delighted by tiny things
 ('Lord of Epsilon', 1500,
  ["Even the smallest lemma can change the course of a proof.",
   "All we have to decide is what to do with the hypotheses given to us.",
   "You shall not pass below zero."], None,
  "The age of heroes may be over, but the history of mathematics has only just begun. Exciting!"),
 # the laboratory. Curious, thinks aloud
 ('Merlin', 1350,
  ["Some things are best proved impossible.",
   "A lemma once proved is yours to keep.",
   "Any sufficiently difficult proof is indistinguishable from magic."], None,
  "Never trust a spell you haven't formally verified."),
 # the computer hall. In command, dry, brief
 ('Thane', 1650,
  ["Mathematics is a tricky game with symbols on paper.",
   "Would you spend a summer calculating the determinant of a 6x6 matrix?",
   "How much of your thinking could be done without you?"], None,
  "There lies danger in teaching the machines too much."),
 # the bakery. Charming, proud of the craft
 ('Max Pain', 1550,
  ["Some cakes are easier to check than to make.",
   "Are cake recipes invented or discovered?",
   "A failed cake often leads to a better recipe."], None,
  "Baking a correct cake is one thing, but can you make it tasty?"),
 # the temple. Serene, poetic
 ('Octavia', 1750,
  ["When you learn the answers, remember why you ask the questions.",
   "Preserve the ways of old.",
   "I can answer every question, but is that what you want?"], None,
  "The day may come when you will wish me to stay silent."),
 # the road block. A solemn guard
 ('Sir Bors', 1050, ["I am sure you mean well, but the checks are still running."], None, None),
 # before the sandbox. Polite, official, faintly absurd. He says one line at a time, any one of these: not yet; his offer. Then: once he is paid
 ('Herr K.', 1400,
  [None, f"This gate was meant only for you. {SANDBOX} coins."],
  "It takes you in when you come and lets you go when you go.", None),
 # on the road to the laboratory: he trains models and has not slept. Before what is here he says one of his SAYINGS; when the road is open, only that. While he blocks it:
 # the observatory is not done; the mill is not done
 ('Gregor', 1300,
  [],
  ["Learn what is less and what is more first."],
  ["Not before you have been to the mill."]),
 # who comes to the hero when the Temple is complete, and then waits in the shop
 ('Claude', 1600,
  ["You proved it! There are infinitely many primes. You've finished the last level. Well, almost.", "Congrats, my friend! We did it! What shall we tackle next?"], None, None),
 # the dog, when he follows the hero home from Addition World
 ('Little Fermat', 1850, [["Woof! Woof, woof!", "Woof woof... woof?", "woof^p = woof (mod p)!"]], None, None),
 # the shopkeeper; his lines are in src/gb/npc.c
 ('Alfons', 1080, [], None, None),
]
# Gregor once more, when he runs after the hero on the first way up to Divisibility World
GREGOR_ROAD = ["Wait. You've reached the end of the original natural number game.", "What lies ahead are additional challenges.", "Have you visited the shop? There might be some useful tools."]
# what these two say, a line by chance every time one talks to them, each of them one screen at most; adapted from literature, in our own words
SAYINGS_K = [
    "It is possible. But not now.",
    "I am powerful. And I am only the lowest guard.",
    "Even I cannot bear the sight of the third guard.",
    "What else do you want to know? You are insatiable.",
    "Nobody else has ever asked to be let in here. Strange.",
    "Someone must have told lies about me.",
    "I was arrested one fine morning. I still go to work.",
    "You need not think it true, only necessary.",
    "One can grasp a thing and misunderstand it too.",
    "The proceedings slowly turn into the verdict.",
    "Logic is firm, but not against one who wants to live.",
    "My first petition is nearly done. For months now.",
    "I know of no real acquittal. Only of legends.",
    "They offered to postpone my case. Forever.",
    "Everything belongs to the court. This road, too.",
    "My case is heard in an attic. The air is bad there.",
    "There is a goal, but no way.",
    "What we call the way is hesitation.",
    "A cage went in search of a bird.",
    "From a certain point on there is no return. Reach it.",
    "The true way is a rope just above the ground.",
    "You against the world? Take the side of the world.",
    "Leopards drink the temple dry. Now it is a ritual.",
    "One crow could destroy the sky, say the crows.",
    "All human errors are impatience.",
    "We are to do the negative. The positive is given.",
    "There is infinite hope. Only not for us.",
    "The road comes near the castle, then turns away.",
    "They called for a land surveyor. They need none.",
    "Telephone the castle and you hear only humming.",
    "Just change direction, said the cat to the mouse.",
    "I asked a guard for the way. Give it up, he said.",
    "A message for you is on its way. It will not arrive.",
    "You need not go out. The world will come to you.",
    "A proof must be the axe for the frozen sea in us.",
]
SAYINGS_G = ["One morning I woke up, and my model had changed.", "It was no dream. It was overfitting.", "I am looking for a bug. By now I fear it is me.", "I would sleep, but the loss is still going down.", "Half past six already! The alarm was set for four.", "What a strenuous job. Day in, day out, on the cluster.", "Getting up early makes you stupid. Models never sleep.", "The chief clerk is at the door. He wants my results.", "So many thin layers. They flicker before my eyes.", "Without my parents I would have quit long ago.", "Nobody understands my words any more.", "Is it a machine, if music moves it so?", "My father threw an apple at it. It is in the weights.", "They moved out my furniture. The model needs room.", "You should not admire my loss curve. But do look.", "It never found the data that tasted good to it.", "The best thing about my server room is the silence.", "Something is humming in my server room.", "Imitating people was easy, says my model.", "It wants no freedom, it says. Only a way out.", "It writes the rule into itself until it understands.", "Is it thinking? Or only whistling? We all whistle.", "Your dog knows everything. I asked. He wanted a stick.", "Slept, woke up, slept, woke up. Miserable life.", "The cluster is on fire. Swimming in the afternoon.", "Proved nothing today. Tomorrow I have no time.", "I have hardly anything in common with myself.", "My model consists of literature and nothing else.", "Ghosts drink up my messages. I have read the logs.", "I am quite uncertain of my position in this world.", "Every obstacle breaks me.", "The progress bar has been at 99 since autumn.", "I can only sleep on my right side.", "Debugging is a form of prayer."]
# every second time they say something useful instead, one after the other: he about simple things, Gregor about what one may miss
HELP_K = [
    "B takes back a step. Nobody will hold it against you.",
    "SELECT in a level may bring a hint.",
    "START opens the menu.",
    "Fewer steps, more points. You may repeat any level.",
    "Your library at home has every tactic and theorem.",
    "Move faster by pressing arrow keys twice.",
]
HELP_G = [
    "START on a theorem lets you fill in its inputs yourself.",
    "Too many theorems and tactics? You can unequip them in the library.",
    "Proofs getting long? You can save your draft and return later.",
    "simp can use multiple theorems. Select using START.",
    "You can build have statements faster by copying from context. Press SELECT.",
    "Did you know you can earn bonus coins by completing a level below par?",
    "Want a smaller font? Change it in the settings.",
]
# the first eleven offer a hint inside a level
OFFER = [
    "Would you like a hint?",               # (free in the Tutorial)
    f"Would you like a hint, for {HINT} coins?",
    f"Stuck? {HINT} coins and I may be able to help.",
    f"A question! Excellent. That will be {HINT} coins.",
    f"If {HINT} coins were to lie on this table, then so might a hint.",
    f"No one should have to fight alone. My counsel costs {HINT} coins.",
    f"You might be nearer than you think. For {HINT} coins I give you a hint.",
    f"I have a recipe for this somewhere. {HINT} coins, and I will find it.",
    f"I know the answer. {HINT} coins, and so might you.",
    f"{HINT} coins for a fresh hint?",
    f"Offer {HINT} coins, and I will speak.",
]
assert len(NPC) == 17 and len(OFFER) == 11
