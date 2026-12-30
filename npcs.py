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
  None,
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
  [["You are absolutely right! There are infinitely many primes.", "And what a lovely proof. I would not change a thing.",
    "One theorem here needs more than a margin. I am happy to help with it. Ask for me at the shop."],
   # and once Fermat's Last Theorem is proved, before the credits
   ["There you are! We did it. Fermat's Last Theorem is proved, and on a Game Boy at that.", "He had no room in the margin. We had 128 kilobytes, and it was just enough.",
    "You carried the question all the way here. That was the hard part. Thank you.", "I think I will stay for a while. Your dog says there is room in the house."]], None, None),
 # the dog, when he follows the hero home from Addition World
 ('Little Fermat', 1850, [["Woof! Woof, woof!", "Woof woof... woof?", "Woof^p = woof (mod p)!"]], None, None),
 # the shopkeeper; his lines are in gb/npc.c
 ('Alfons', 1080, [], None, None),
]
# the first time in a world: a greeting; the world's explanation follows by itself
HELLO = [
    "Good day, and welcome. We take nobody's word for anything here.",
    "Good morning! Come in. Nothing here hurts, if you take it step by step.",
    "Well now, a visitor. Mind the millstone.",
    "Oh, hello! You are just in time. We are about to do something wonderful.",
    "Good evening, and welcome to my house. If you enter, then you are my guest.",
    "Welcome to my castle! Everything you prove here, you may keep.",
    "Ah, a visitor, how lovely! Come closer. The small things are the best ones.",
    "Who is there? Oh, good, an assistant. Do not touch anything that glows.",
    "You are on time. Good. The machines are warm.",
    "Bonjour, mon ami! Smell that? Fresh numbers, cut this morning.",
    "Welcome. It is quiet here. Listen, and you will hear them, one by one.",
]
# Gregor once more, when he runs after the hero on the first way up to Divisibility World
GREGOR_ROAD = ["Wait. What lies ahead is harder.", "Nobody remembers writing it. I asked my model. It said nothing."]
# what these two say, a line by chance every time one talks to them; adapted from literature, in our own words
SAYINGS_K = [
    "It is possible. But not now.",
    "I am powerful. And I am only the lowest guard.",
    "Behind this gate stands another guard, and behind him a third. Even I cannot bear the sight of him.",
    "What else do you want to know? You are insatiable.",
    "Everyone strives for the law. How is it that in all these years nobody but you has asked to be let in?",
    "Someone must have told lies about me. One fine morning I was arrested.",
    "I am under arrest. It need not keep me from my work.",
    "You need not think it true, only necessary.",
    "To understand a thing rightly and to misunderstand the same thing do not entirely exclude each other.",
    "The verdict does not come all at once. The proceedings turn into it little by little.",
    "Logic is unshakeable, but it cannot withstand someone who wants to live.",
    "My lawyer says that my first petition is nearly finished. He has said so for months.",
    "There is a real acquittal. I know of no case in which it was granted.",
    "They have offered me postponement. It keeps the trial at its lowest stage, forever.",
    "Everything belongs to the court. This road, too.",
    "My case is taking place in an attic. The air there is very bad.",
    "There is a goal, but no way. What we call the way is hesitation.",
    "A cage went in search of a bird.",
    "From a certain point on there is no going back. That is the point to reach.",
    "The true way goes along a rope, just above the ground. It seems made to be stumbled over.",
    "In the struggle between you and the world, take the side of the world.",
    "Leopards break into the temple and drink the vessels dry. It happens every time. By now it is part of the ceremony.",
    "A single crow could destroy the sky, say the crows. No doubt. It proves nothing against the sky.",
    "All human errors are impatience: breaking off the method too soon.",
    "To do the negative is our task. The positive has been given to us already.",
    "There is hope, an infinite amount of it. Only not for us.",
    "The road does not lead to the castle. It only comes near, and then, as if on purpose, it turns away.",
    "I was called here as a land surveyor. We need no land surveyor, they tell me.",
    "When you telephone the castle, you hear a humming, as of countless voices. It is the only true thing they will tell you.",
    "The world gets narrower every day, said the mouse. You only have to change direction, said the cat, and ate it.",
    "I asked a guard for the way. From me? he said. Give it up, give it up.",
    "The emperor has sent you a message. The messenger is still pushing his way through the innermost chambers.",
    "What cannot be grasped cannot be grasped. That is all the parables say, and we knew that before.",
    "You need not leave your room. Sit at your table and listen. The world will offer itself to you.",
    "A proof must be the axe for the frozen sea in us.",
]
SAYINGS_G = [
    "One morning I woke up from uneasy dreams, and my model had changed.",
    "What has happened to me? I thought. It was no dream. It was overfitting.",
    "I am looking for a bug. By now I fear it is me.",
    "I would sleep, but the loss is still going down.",
    "Half past six already! The alarm was set for four. The training has not even begun.",
    "What a strenuous job I have chosen. Day in, day out, on the cluster.",
    "Getting up so early makes you quite stupid. People need their sleep. Models do not.",
    "The chief clerk is at the door. He wants to know where my results are.",
    "It has a great many layers, pitifully thin ones. They flicker helplessly before my eyes.",
    "Were it not for my parents, I would have given notice long ago.",
    "Nobody understands my words any more. To me they seemed clear enough.",
    "My sister plays the violin. The model listens. Is it a machine, if music moves it so?",
    "My father threw an apple at it. The apple is still in there, somewhere in the weights.",
    "They moved out all my furniture, so that the model has more room.",
    "You must get rid of the idea that this is Gregor, said my sister. Which of us did she mean?",
    "I always wanted you to admire my loss curve. But you should not admire it.",
    "Why does it eat so little? It never found the data that tasted good to it.",
    "I have finished my server room, and it seems to be a success. The best thing about it is the silence.",
    "Something is humming in my server room. I dig and dig, and it is equally loud everywhere.",
    "It was so easy to imitate people, says my model. It could spit on the very first day.",
    "It did not want freedom, says my model. Only a way out. Right, left, wherever.",
    "It is a peculiar apparatus. It writes the rule into itself until it has understood it.",
    "Is it really thinking? Or is it only whistling? We all whistle.",
    "All knowledge is contained in the dog. I asked yours. He wanted a stick.",
    "Slept, woke up, slept, woke up. Miserable life.",
    "The cluster is on fire. In the afternoon, swimming.",
    "Proved nothing today. Tomorrow I have no time.",
    "What do I have in common with my model? I have hardly anything in common with myself.",
    "My model consists of literature. It is nothing else and can be nothing else.",
    "Messages rarely arrive. Ghosts drink them up on the way. I have read the logs.",
    "I stand by the road and am quite uncertain of my position in this world.",
    "Some break every obstacle. Every obstacle breaks me.",
    "I have been told to wait. So I wait. The progress bar has been at 99 since autumn.",
    "Forget the nonsense and sleep a little longer, I told myself. But I can only sleep on my right side.",
    "Debugging is a form of prayer.",
]
# the first eleven offer a hint inside a level
OFFER = [
    f"I would gladly give you a hint. It is {HINT} coins, if you wish.",
    f"You have been at this for a while. Shall I help, for {HINT} coins?",
    f"Jammed, is it? Happens to every mill. {HINT} coins and I have a look.",
    f"A question! Excellent. That will be {HINT} coins.",
    f"A count never sells anything. But if {HINT} coins were to lie on this table, then so might a hint.",
    f"No one here has to fight alone. My counsel costs {HINT} coins.",
    f"You are much nearer than you think. For {HINT} coins I show you how near.",
    f"I have a recipe for this somewhere. {HINT} coins, and I will find it.",
    f"I know the answer. {HINT} coins, and so do you.",
    f"You look hungry for a hint. {HINT} coins, fresh from the oven?",
    f"You are looking for something. For {HINT} coins, I will point to it.",
]
assert len(NPC) == 17 and len(OFFER) == len(HELLO) == 11
