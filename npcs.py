"""The people of the game: who they are and what they say. gen_npcs.py turns this into gb/npcdata.c and gb/npclines.c.
Each has a manner of speaking, not a joke. What they teach must stay correct and clear."""
import re
_sv = open('/home/claude/nng2/gb/save.h').read()
SANDBOX, HINT = (re.search(rf'#define {n} (\d+)', _sv)[1] for n in ('SB_PRICE', 'HINT_PRICE'))
# name; pitch of the voice; three hints about the world (a list: several pages); a special talk or None
NPC = [
 # a helpful, competent and wise teacher
 ('Prof. van Zorn', 1420,
  ["If both sides of an equation are identical, rfl proves it.", "Given h: a = b, the tactic rw [h] replaces a by b. It does so throughout the goal.", "Should you be stuck, press SELECT in a level. I shall gladly explain."],
  ["Good day, and welcome to the school.", "We shall study the natural numbers: 0, 1, 2 and so on.", "Every statement needs a proof. We accept nothing on trust.", "Please follow the corridor. Each circle is a level."]),
 # calm, practical, looks after people
 ('Nurse Gale', 1800,
  ["Most proofs here go by induction. First look after zero, then after succ n.", "add_zero and add_succ tell you how to add on the right. You can rely on them.", "A lemma you have proved stays with you. Use it in every later level."], None),
 # an old miller: slow, plain, content
 ('Old George', 1300,
  ["a * succ b is a * b + a. That is mul_succ. One more turn of the wheel.", "Induction again. It worked for sums. It works for products.", "Keep add_comm and add_assoc at hand. Good old tools."], None),
 # the calm of a dojo, and an unstoppable enthusiasm for proofs that a computer has checked
 ('Sensei', 1200,
  ["a ^ succ n is a ^ n * a. That is pow_succ. Practise it until it is boring.", "0 ^ 0 is 1 here. People worry about that. We define it, and all is well.", "The last level is Fermat's Last Theorem. It is easy to state. That is the great thing about it."],
  ["You have come to the end of what your hands can do.", "But who says that a proof must be written by a human?"]),
 # the station: punctual and very literal
 ('Mr. Carroll', 1100,
  ["P -> Q means: if P, then Q. It runs in one direction only.", "The goal is P -> Q? Then intro h, and you have P.", "exact h, if h is exactly the goal. Almost is not exact."], None),
 # a knight: formal, brave, encouraging
 ('Sir Axel', 1000,
  ["From a + n = b + n you may strike out n. The word is add_right_cancel.", "If a + b = 0, then both of them are 0. Neither can hide.", "Divide what is too strong for you. cases splits a number into zero and a successor."], None),
 # the observatory at night: quiet, attentive
 ('Master Tom', 1700,
  ["a ≤ b means: b = a + c for some c. The c is the distance.", "To prove a ≤ b, name the distance. use c does that.", "Is a ≤ b given? Then a distance is hidden in it. cases brings it to light."], None),
 # the laboratory: impatient, exacting
 ('Dr. Appleby', 1250,
  ["You want to cancel a factor? Show me first that it is not 0.", "If a * b = 0, then a = 0 or b = 0. There is no third case.", "a ≠ 0 means: a = 0 leads to False. Work with that."], None),
 # the computer hall: dry, quick, precise
 ('Miss Byron', 1850,
  ["simp rewrites with a list of lemmas until nothing changes. I find that restful.", "decide settles equations between concrete numbers. No ideas required.", "With good rules a proof becomes a computation. Choose them well."], None),
 # the bakery: warm, generous, proud of exact portions
 ('Chef Etienne', 1600,
  ["a divides b if b = a * c for some c. Nothing may be left over.", "To show that a divides b, bring me the c. use c does that.", "1 divides everything, and everything divides 0. A generous rule."], None),
 # the temple: brief and certain
 ('The Oracle', 1750,
  ["A prime has exactly two divisors: 1 and itself.", "Every number above 1 has a prime divisor. Seek it.", "2 is the only even prime. It stands alone."], None),
 # the man at the road block: he knows nothing about it
 ('Leo', 1150, ["The road is closed at the moment. I only work here."], None),
 # the man before the sandbox: careful, checks everything twice. Not yet; his offer; too few coins; once he is paid
 ('Herr K.', 1400,
  [["Behind these clouds is the sandbox. It is a full proof checker.", "You can define and prove what you like there. Within limits. There are always limits.", "Complete the levels of the game first.", "Then you can push Game Boy Lean to its full potential."],
   ["You have come a long way. I have checked it twice.", f"I can open the sandbox for you. The price is {SANDBOX} coins.", "Do you want to pay?"],
   [f"The sandbox costs {SANDBOX} coins. I have counted yours. They are not enough.", "Perfect levels and proofs under par earn more."]],
  ["Thank you. The way is free. As far as I can tell."]),
 # the shopkeeper; his lines are in gb/npc.c
 ('Alfons', 1080, [], None),
]
# what the first eleven say inside a level: three ways to begin an explanation; after a level; the offer of a hint; before the hint
# that was bought; too few coins; no hint for this position
LINES = [
 ["Let us begin.", "Observe closely.", "Take your time.", "Very well done.", f"I can give you a hint. It costs {HINT} coins. Do you wish to have it?", "A good question is half the answer.", "I regret that you have not enough coins. Read the goal once more.", "I have no hint for this position. Perhaps undo a few steps."],
 ["Stay calm.", "One step at a time.", "No need to rush.", "See? That went well.", f"You look stuck. A hint costs {HINT} coins. Shall I help?", "Good. Listen, and then try again.", "Not enough coins, dear. Rest a moment, then look again.", "I cannot help you here. Undo a few steps first."],
 ["Slow and steady.", "No hurry.", "Same as ever.", "That is good work.", f"Stuck? Happens to all of us. {HINT} coins and I tell you.", "Fair is fair. Here it is.", "Your purse is empty. Never mind. Think it over.", "I do not know this path. Go back a bit."],
 ["Breathe. Then prove.", "No hand-waving here.", "This one is great fun.", "Beautiful. And the computer agrees.", f"The student asks. Excellent! {HINT} coins, and I point the way.", "Good. Now make it precise.", "No coins? Then find it yourself. That is the best way to learn anyway.", "You have left the path. Interesting! But undo a few steps."],
 ["Right on time.", "Mind every word.", "One word at a time.", "Arrived as planned.", f"If you pay {HINT} coins, then you get a hint. Do you pay?", "Paid. Therefore, a hint.", "You cannot pay. Therefore, no hint.", "No hint leaves from here. Please go back a few steps."],
 ["Stand firm.", "To the task.", "Have courage.", "Bravely done.", f"You need not fight alone. My counsel costs {HINT} coins. Agreed?", "Then hear my counsel.", "Your purse is light. Your head is not. Go on.", "I do not know this ground. Fall back a few steps."],
 ["Look closely.", "The night is long.", "Quietly now.", "Clear as the sky tonight.", f"I have seen something. {HINT} coins, and I show you.", "There. Do you see it?", "Not enough coins. Keep looking. It is there.", "Too many clouds. I see nothing from here. Go back a little."],
 ["Check your assumptions.", "Quickly, please.", "Nothing is obvious.", "Confirmed.", f"Still no result? A hint costs {HINT} coins. Yes or no?", "Good. Write it down.", "Not enough coins. Repeat the experiment.", "No data for this case. Undo a few steps."],
 ["Be exact.", "This can be done.", "Read it twice.", "Correct. As expected.", f"I know the answer already. You can have it for {HINT} coins.", "A sensible decision.", "Your balance says no. So do I.", "Undefined. Undo a few steps."],
 ["Everything is ready.", "With care, please.", "Now, the good part.", "Perfect. Nothing left over.", f"A little help from the kitchen? That is {HINT} coins.", "With pleasure. Here you are.", "Too few coins. I am sorry. Try once more, you are close.", "This is not on the menu. Go back a few steps."],
 ["Listen.", "Few words suffice.", "It is already decided.", "It was always true.", f"You seek an answer. It costs {HINT} coins.", "Then hear it.", "You cannot pay. The question remains.", "There is only silence here. Turn back a few steps."],
]
assert len(NPC) == 14 and len(LINES) == 11 and all(len(l) == 8 for l in LINES)
