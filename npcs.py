"""The people of the game: who they are and what they say. gen_npcs.py turns this into gb/npcdata.c and gb/npclines.c.
Each has a voice of their own, in whole sentences. They hint and do not lecture, and never repeat what the level says; what they
teach must stay correct."""
import re
_sv = open('/home/claude/nng2/gb/save.h').read()
SANDBOX, HINT = (re.search(rf'#define {n} (\d+)', _sv)[1] for n in ('SB_PRICE', 'HINT_PRICE'))
# name; pitch of the voice; three talks about the world (a list: several pages); a special talk or None; once the world is complete
NPC = [
 # the school. Courteous, patient, competent
 ('Prof. van Zorn', 1420,
  ["If both sides look the same to you, rfl will gladly confirm it.",
   "An equation lets you exchange one thing for another. That is what rw is for.",
   "Should you get stuck, press SELECT in a level. I am never far away."],
  ["Good day, and welcome. We study the natural numbers here.", "We take nobody's word for anything.", "Do follow the corridor. Each circle is a level."],
  "Lean is a bit like a pedantic uncle who always wants to know all the details. And the worst part is, he is usually right."),
 # the hospital. Warm, thoughtful, sees the pattern behind things
 ('Dr. Rieux', 1700,
  ["Look after zero first, then see how each number leads to the next. You will meet this pattern everywhere.",
   "Adding on the right is easy by definition. On the left, somebody has to do the work.",
   "Keep what you prove. It has a way of coming back when you need it."], None,
  "Others study things. I study how everything is connected, and then how the connections are connected."),
 # the mill. Slow, rustic
 ('Der Müller', 1250,
  ["My wheel does the same thing every time round, you know. Your induction is no different.",
   "Well now, what worked for sums will do for products.",
   "I still use my old tools, add_comm and add_assoc. Never let me down."], None,
  ["I built an oven, you see. Not for bread, for making ovens. Took me a good while.", "Now I can finally get back to baking. Meta bread, mostly."]),
 # the dojo. Serene, until the enthusiasm breaks through
 ('Sensei', 1200,
  ["People get terribly worried about 0 ^ 0. We just say it is 1 and get on with it. Isn't that wonderful?",
   "One more in the exponent is one more factor. Honestly, that is the whole secret.",
   "Have you seen the last level? A child could understand it. The question, I mean."],
  ["Ah, this one! ****************************************************************", "And then one day somebody had simply written down the whole proof. And it compiled!", "Not a human, by the way. You might want to ask Alfons."],
  ["****************************************", "**********************************************************************************************", "Come and watch!"]),
 # his palace. A nobleman, host and never servant; gracious, a little amused, impeccably logical
 ('The Count', 1100,
  ["Whoever has my invitation may enter. It does not follow that everyone in here was invited.",
   "One assumes the first part and sees where it leads. In good society we call that intro.",
   "I asked for exactly this, and you bring me nearly this. Do take it back."], None,
  ["**************************************************************", "I am told no good house is without it. You shall have my own copy."]),
 # the castle. A generous king who builds for others
 ('Lionheart', 1000,
  ["What stands on both sides of the wall can be taken away, and the wall stays level.",
   "If all of it together is nothing, then every part was nothing. There is no hiding from that.",
   "When something is too strong for you, divide it: zero on one side, a successor on the other."], None,
  ["My first castle was fine, and so were the second and the third.", "But the fourth I built with tools made in the castle itself."]),
 # the observatory. Gentle, majestic, delighted by tiny things
 ('Lord of Epsilon', 1500,
  ["Between a and b there is always something to add, even if it is nothing. I collect such things.",
   "You only have to say how far it is. use will take your word for it, and then ask for proof.",
   "When they give you an inequality, open it carefully. There is a number inside."], None,
  "The age of heroes may be over, but the history of mathematics has only just begun. Exciting!"),
 # the laboratory. Curious, thinks aloud
 ('Merlin', 1350,
  ["Never put zero into the cauldron. Or do, but then everything else is gone, and don't say I didn't warn you.",
   "If the product has vanished, one of the ingredients must have been zero. I checked twice.",
   "To show that two things differ, pretend they are the same and wait for the bang."], None,
  ["*****************************************************************************", "************************************************** The spell was fine."]),
 # the computer hall. In command, dry, brief
 ('Thane', 1650,
  ["I give an order once. The machines repeat it until nothing changes.",
   "You are still doing that by hand? How charming.",
   "Some questions need no idea at all. They only need to be decided."], None,
  ["********************************************************************", "You would not believe how much bad temper that has prevented."]),
 # the bakery. Charming, proud of the craft
 ('Max Pain', 1550,
  ["Mon ami, a good baker leaves nothing on the board. Not a crumb!",
   "You say it divides? Then tell me how many pieces, and I believe you.",
   "One goes into everything, and everything goes into zero. Even my cousin's baguettes."], None,
  ["Anyone can bake a cake that is correct.", "But a cake that is correct, and beautiful, and that everyone can understand?", "For this, mon ami, they come to me."]),
 # the temple. Serene, poetic
 ('Octavia', 1750,
  ["You may count them for as long as you like. They will not run out.",
   "Only one and itself may enter. That is what makes it whole.",
   "In every number above one, a prime is waiting to be found."], None,
  ["***********************************************************************************************************", "You would need a larger kitchen."]),
 # the road block. A solemn guard
 ('Sir Bors', 1050, ["Halt! I am sure you mean well, but the checks are still running."], None, None),
 # before the sandbox. Polite, official, faintly absurd. Not yet; his offer; once he is paid
 ('Herr K.', 1400,
  [["Of course you may enter. Only not now. There are some levels to complete first, I am told.", "By whom, I have never been able to find out."],
   ["It turns out this gate was meant for you all along.", f"There is a fee of {SANDBOX} coins."]],
  "Everything seems to be in order. I find that suspicious, but go ahead.", None),
 # the shopkeeper; his lines are in gb/npc.c
 ('Alfons', 1080, [], None, None),
]
# what the first eleven say inside a level: three ways to begin an explanation; after a level; the offer of a hint; before the hint
# that was bought; no hint for this position
LINES = [
 ["Let us have a look at this together.", "Take your time with this one.", "You are ready for this.",
  "Very well done. I expected no less.", f"I would gladly give you a hint. It is {HINT} coins, if you wish.", "Asking is a skill, too.",
  "I have no advice for this position. Perhaps undo a few steps?"],
 ["Let us see what we have here.", "This looks worse than it is.", "I like this one, it has a nice shape.",
  "There. And now you know why it is true.", f"You have been at this for a while. Shall I help, for {HINT} coins?", "Good. Let us look at it from the other side.",
  "I have not seen a case like this. Go back a little and we start again."],
 ["Well now, let us see.", "No hurry, the river won't run away.", "Same grain, finer flour.",
  "Now that is good flour.", f"Jammed, is it? Happens to every mill. {HINT} coins and I have a look.", "Much obliged. Now, here is what I would do.",
  "Can't say I know this one. I would go back a bit."],
 ["Breathe in. Oh, this is a good one!", "No hand-waving in this dojo, please.", "Calm mind. Then it gets exciting.",
  "Brilliant! And the computer agrees with you.", f"A question! Excellent. That will be {HINT} coins.", "Right. Now make this completely precise.",
  "Well, this is interesting, I have no idea where you are. Undo a few steps?"],
 ["Ah, there you are. I was expecting you.", "This one has been in my family for ages.", "I trust you have read the statement.",
  "It follows, and most elegantly.", f"A count never sells anything. But if {HINT} coins were to lie on this table, then so might a hint.", "And therefore, on my word of honour:",
  "I own this palace, and even I have never been in this wing. Go back a few steps, I insist."],
 ["Come, this wall needs one more stone.", "Take heart, you are well prepared.", "I hoped you would get this far.",
  "Good work. Others will build on that.", f"No one here has to fight alone. My counsel costs {HINT} coins.", "Then stand beside me and listen.",
  "I built this castle, and yet I do not know this corner. Let us go back."],
 ["Come closer, it is easy to miss.", "A small step, but a lovely one.", "My realm is tiny, please mind your feet.",
  "How nice. There is no gap left at all.", f"You are much nearer than you think. For {HINT} coins I show you how near.", "There, just beside what you were looking at.",
  "You have wandered rather far out. Come back a few steps, there is no rush."],
 ["Now, what happens if we do this?", "Ah, I have been wanting to try this one.", "Stand back a little. Just in case.",
  "It worked! I mean, of course it did.", f"I have a recipe for this somewhere. {HINT} coins, and I will find it.", "Here it is, under the frog.",
  "Curious, this has never happened before. Undo a few steps, quickly."],
 ["The machines are ready. Are you?", "This can be done in fewer steps.", "Tell it exactly what you want.",
  "Efficient. I approve.", f"I know the answer. {HINT} coins, and so do you.", "Sensible.",
  "Not even my machines know what you did there. Undo it."],
 ["Ah, you come at the right moment!", "This one, I made it especially for you.", "Careful, it is still hot.",
  "Magnifique! One could put it in the window.", f"You look hungry for a hint. {HINT} coins, fresh from the oven?", "Voila, and mind your fingers.",
  "This is not one of my recipes. Go back a little, yes?"],
 ["Be still for a moment, and look.", "This was true long before us.", "There is a simple reason. There often is.",
  "Yes. It could not have been otherwise.", f"You are looking for something. For {HINT} coins, I will point to it.", "It has been in front of you.",
  "I hear nothing in this place. Turn back a few steps."],
]
assert len(NPC) == 14 and len(LINES) == 11 and all(len(l) == 7 for l in LINES)
