"""Edits applied to the converted NNG4 texts. Only removals of web-UI instructions,
or minimal rewording of those instructions to the Game Boy controls. (old, new) pairs; old must exist."""
O = {
 'GAME': [('To start, click on "Tutorial World".', 'To start, choose Tutorial World.'),
          ('|More|Click on the three lines in the top right and select "Game Info" for resources, links, and ways to interact with the Lean community.', '')],
 'W0': [(' Click on "Start" below to begin your quest.', '')],
 'W4': [('|Click on "Start" to proceed.', '')],
 'W5': [('|Click on "Start" to proceed.', '')],
 'W6': [('|Click on "Start" to proceed.', '')],
 'W8': [('|Click on "Start" to proceed.', '')],
 'L0I': [('in the Objects below,', 'above the goal,')],
 'L0C': [(' If you ever want information about the rfl tactic, you can click on rfl in the list of tactics on the right.',
          ' If you ever want information about the rfl tactic, look it up in Tactic help in the START menu.'),
         ('|Now click on "Next" to learn about the rw tactic.', '')],
 'L0H0': [('you can enter it in the text box under the goal and hit "Execute".', 'press A and choose it from the list of tactics.')],
 # remarks without any help in them: not offered as hints, since hints cost coins
 'L1H1': None, 'L2H1': None, 'L49H1': None, 'L75H2': None,
 'L2I': [(' Check out the "012" tab under "Theorems" on the right for this and other proofs.', '')],
 'L3I': [(' Type and then hit the space bar to get this arrow.', ' In the lemma list, press LEFT or RIGHT to get this arrow.')],
 'L6I': [(' Switch between the + (addition) and 012 (numerals) tabs under "Theorems" on the right to see which proofs you can rewrite.', '')],
 'L7C': [('|Optional extra: you can run this proof yourself. Switch the game into "Raw code" mode by clicking on the >_ button in the top left. You can now see your proof written as several lines of code. Move your cursor between lines to see the goal state at any point. Now cut and paste your code elsewhere if you want to save it, and paste the above proof in instead. Move your cursor around to investigate. When you\'ve finished, use the >_ menu again to move back into "Typewriter" mode.', ''),
         ('Click "Home" to go back to the overworld, and select Addition World', 'Go back to the world map and select Addition World')],
 'L8I': [('|(By the way, if you are still in the "Raw code" mode from the last world, you can swap back to "Typewriter" mode by clicking the >_ button in the top right.)', '')],
 'L8H0': [('by typing:', 'with:')],
 'L8H1': [('visible in your inventory', 'visible in your lemma list')],
 'L9H1': [('I suggest you delete this line and try a different approach.', 'I suggest you undo this step and try a different approach.')],
 'L9H2': [(" Put your cursor on any succ in the goal or assumptions to see what exactly it's eating.", '')],
 'L10I': [('Look in your inventory', 'Look in your lemma list')],
 'L11H0': [(" If you are not sure where the brackets are in an expression, just hover your cursor over it and look at what gets highlighted. For example, hover over both + symbols on the left hand side of the goal and you'll see where the invisible brackets are.", '')],
 'L12C': [('|Click "Home" and make your choice.', '')],
 'L13I': [('See the new "*" tab in your lemmas, containing mul_zero and mul_succ.', 'See the new lemmas mul_zero and mul_succ.')],
 'L15I': [(" If you can't remember what it is, you can go back to the home screen by clicking the house icon and then taking a look. You won't lose any progress.", '')],
 'L22I': [('Check out the Pow tab in your list of theorems', 'Check your list of theorems')],
 'L34I': [(' Remember you can click on apply or any other tactic on the right to see', ' Remember you can look up apply or any other tactic in Tactic help to see')],
 'L35I': [(' Click on this theorem in the Peano tab for more information.', ' Press SELECT on this theorem in the lemma list for more information.')],
 'L35H2': [(' Type ← with .', '')],
 'L36I': [(' (assuming you\'re in "Typewriter" mode)', '')],
 'L36C': [(', which you can view by clicking on the tactic in the list on the right.', ', under Tactic help.')],
 'L38I': [('if you need help then click on "Show more help!".', 'if you need help then press SELECT twice for a hint.')],
 'L40I': [(' To learn about this result, click on it in the list of lemmas on the right.', ' To learn about this result, press SELECT on it in the list of lemmas.')],
 'L42C': [(' Click "Home" and decide your route.', '')],
 'L45C': [(' If you want to inspect it, you can go into "Raw code" mode by clicking >_ in the top left and then just cut and paste the proof and move your cursor around it to see the hypotheses and goal at any given point (although you\'ll lose your own proof this way). Click >_ to get back to "Typewriter" mode.', '')],
 'L46H0': [('in the inventory', 'in the lemma list')],
 'L46H1': [('in the inventory', 'in the lemma list')],
 'L48C': [(' Click on "Home" to access it.', '')],
 'L52H0': [('cases {hxy} with a ha.', 'cases {hxy}.')],
 'L52H1': [('with cases {hyz} with b hb.', 'with cases {hyz}.')],
 'L55I': [(" You won't need to type it, but you can type it with or.", '')],
 'L55H0': [('cases {h} with hx hy.', 'cases {h}.')],
 'L56I': [('retry from the beginning and click on "Show more help!"', 'retry from the beginning and press SELECT twice for a hint.')],
 'L56H1': [('cases {hd} with h1 h2.', 'cases {hd}.')],
 'L56H2': [('cases {h2} with e he.', 'cases {h2}.')],
 'L56H3': [('cases {e} with a.', 'cases {e}.')],
 'L58C': [(' Type ⊢ with |-.', '')],
 'L59C': [(' Click on "Home" to access it.', '')],
 'L61H0': [('Click on "Show more help!" if you need hints.', 'There is more help if you need it.')],
 'L61H1': [('Start with intro hb.', 'Start with intro.')],
 'L62I': [(" Click on the tactic's name on the right to see what it does.", ' Look it up in Tactic help to see what it does.')],
 'L65H0': [(' (you can type ≠ with ne)', '')],
 'L65H3': [('cases h2 with h0 h1', 'cases h2')],
 'L31I': [("The author of this game, Kevin Buzzard, is working on translating the proof by Wiles and Taylor into Lean, although this task will take many years.|CONGRATULATIONS!|You've finished the main quest of the natural number game! If you would like to learn more about how to use Lean to prove theorems in mathematics, then take a look at Mathematics In Lean, an interactive textbook which you can read in your browser, and which explains how to work with many more mathematical concepts in Lean.",
           "Kevin Buzzard, the author of this game, set out to translate the proof by Wiles and Taylor into Lean, a task expected to take many years. In September 2026, Fermat's Last Theorem was proved in Lean by Claude.|None of your tactics will get you there. But maybe there is a place in town that sells something stronger...")],
 'L31C': [("Either that, or you used magic...", "Or rather, Claude did. Either way, it is in Lean now.")],
 'L77C': [('by clicking on it in the top right.', 'in Tactic help.')],
 'D:TacticDoc:rw': [(' (changes Ys to Xs; get the back arrow by typing eft or .)', ' (changes Ys to Xs)'),
                    (' (changes Xs to Ys in two hypotheses and the goal; get the ⊢ symbol with |-.)', ' (changes Xs to Ys in two hypotheses and the goal)'),
                    ('look it up in the list of lemmas on the right.', 'look it up in the list of lemmas.')],
}

HOWTO = (
 "This is a Game Boy version of the Lean Natural Number Game (NNG4). The levels, texts and hints come from "
 "the original game; here is how the controls work."
 "|MAPS|You start at home. Walk along the road with the D-pad; the Tutorial sits right on it. Each other "
 "world is a circle at the end of a side path, next to a landmark; the circle is filled in once the world is "
 "complete. After the Tutorial, locked worlds (shown with a padlock) are unlocked with coins: walk to one and "
 "press A to unlock it. More advanced worlds cost more, and a world that needs a tactic you have not learned "
 "yet stays locked until you learn it. A enters a world or plays a level, and finished levels can be "
 "replayed. B goes back to the world map, SELECT shows the world's introduction, START opens the menu. "
 "Press A at home to enter your house: it lists the tactics and theorems you have unlocked."
 "|UNLOCKING|Only rfl is known at the start. A tactic or theorem becomes yours when you complete the level "
 "that introduces it; the level itself already lets you use it. Theorems proved in a level are only "
 "available after you have proved them."
 "|PROOF SCREEN|The top shows your variables, hypotheses and the goal (after the turnstile). "
 "Other open goals are listed below it.\nA: tactic menu\nB: undo last tactic\nSELECT: help (the level's text); "
 "press SELECT again for a hint\nSTART: menu (tactic help, restart, back to map)\nUP/DOWN: scroll a long proof state"
 "|TERMS|exact, apply, rw, nth_rewrite and have := take a term, built like in Lean. First pick its head "
 "(a hypothesis or lemma) from the list; START there uses it with no inputs, A opens the term editor. "
 "The statement is shown below the list and SELECT shows a lemma's documentation. For rw and nth_rewrite, "
 "LEFT/RIGHT puts a back arrow (rewrite right to left).\nIn the editor, LEFT/RIGHT moves between the inputs "
 "and the box for a new input. A fills the selected input: a number input opens the number builder, a proof "
 "input opens the list again (choose _ or a hypothesis or lemma, which can take inputs of its own; brackets "
 "are added for you). _ is a placeholder Lean must work out. B clears inputs, START runs the tactic. The "
 "screen shows what the selected input must be and what the whole term proves. As in Lean, every lemma "
 "input is explicit: exact succ_inj _ _ h or exact succ_inj a b h, not exact succ_inj h."
 "|WHERE|If there are hypotheses you are asked where to rewrite or apply (the goal, or at a hypothesis). "
 "rw rewrites every copy of the first match, as in Lean; nth_rewrite asks for the number n first."
 "|DIFFERENCES|For readability on the Game Boy, succ is written S and the number 37 is written 7. "
 "When there are several goals only the current one is shown, with Goal 1/2 at the top. New names are "
 "chosen for you (see below). A rw or nth_rewrite step takes one rewrite at a time; rw [h1, h2] is two steps."
 "|NUMBER BUILDER|use, have :, and number inputs open the number builder. Add symbols in prefix order: "
 "for a + b choose +, then a, then b. _ is a placeholder. B deletes, START finishes."
 "|NAMES|New names: induction n gives d and hd, cases h : a ≤ b gives c and hc, "
 "intro gives h, have gives h2."
 "|COINS|Finishing a level earns coins: more for harder levels, and the most when your proof is as short as "
 "the official solution (par). Replay a level to improve your best and earn the difference. Prices: Addition 30, "
 "Implication 60, Multiplication 80, Algorithm 120, Power 150, Advanced Addition 150, ≤ 200, Advanced "
 "Multiplication 250."
)

# ---- Divisibility/Prime edition: map reveal, unlocked tactics everywhere, style coins
for _a, _b in [
    ("Each other world is a circle at the end of a side path, next to a landmark; the circle is filled in once the world is complete.",
     "Each world is a circle next to its landmark; the circle is filled in once the world is complete. The buildings are always there, but a road only appears once you are ready for it: Addition, Multiplication and Power after the Tutorial, every other world once the worlds it builds on are complete. The sandbox lane opens after Addition World."),
    ("the level itself already lets you use it.",
     "the level itself already lets you use it. A tactic you have unlocked can be used in every level, also in earlier worlds."),
    ("the most when your proof is as short as the official solution (par).",
     "the most when your proof is as short as the official solution (par) and has good style. Style checks that you used what the level teaches, for example the new tactic, rewriting backwards with ←, working at a hypothesis or a theorem the text points you to, and that you kept to it where the text says how to do the proof. Half of the coins depend on style, and the coin screen gives a tip when something was missed."),
    ("Advanced Multiplication 250.", "Advanced Multiplication 250, Divisibility 280, Temple of Primes 320."),
    ("intro gives h, have gives h2.", "intro gives h, have and by_cases give h2."),
]:
    assert _a in HOWTO, _a
    HOWTO = HOWTO.replace(_a, _b)
for _a, _b in [
    ("use, have :, and number inputs open the number builder.",
     "use, have :, by_cases and number inputs open the number builder. In the last two worlds it also offers ∣ (divides), prim (prime) and ! (factorial)."),
]:
    assert _a in HOWTO, _a
    HOWTO = HOWTO.replace(_a, _b)
for _a, _b in [
    ("Half of the coins depend on style, and the coin screen gives a tip when something was missed.",
     "Half of the coins depend on style, and the coin screen gives a tip when something was missed. Beating par earns a bonus of 5 coins for every step under par. The coin screen shows your earlier best plus what this run adds, for example 17 + 3."),
    ("A fills the selected input: a number input opens the number builder,",
     "A fills the selected input: a number input lets you pick a hypothesis instead (the number inputs before it become _, as in succ_inj _ _ h) or opens the number builder,"),
]:
    assert _a in HOWTO, _a
    HOWTO = HOWTO.replace(_a, _b)
for _a, _b in [
    ("Addition, Multiplication and Power after the Tutorial, every other world once the worlds it builds on are complete. The sandbox lane opens after Addition World.",
     "Addition, Multiplication and Power after the Tutorial, every other world once the worlds it builds on are complete. The road snakes upward from your home; the sandbox lane below the Tutorial opens after Addition World. A locked door stands between ≤ World and Advanced Multiplication: it opens once ≤ World and Multiplication World are both complete, and then the road to the last three worlds appears (each still has to be unlocked with coins, and only after the worlds it builds on are complete)."),
]:
    assert _a in HOWTO, _a
    HOWTO = HOWTO.replace(_a, _b)
for _a, _b in [
    ("A locked door stands between ≤ World and Advanced Multiplication: it opens once ≤ World and Multiplication World",
     "A locked door stands between Inequality World and Advanced Multiplication: it opens once Inequality World and Multiplication World"),
    ("Advanced Addition 150, ≤ 200,", "Advanced Addition 150, Inequality 200,"),
]:
    assert _a in HOWTO, _a
    HOWTO = HOWTO.replace(_a, _b)
# ---- tactic shop and strong_induction
for _a, _b in [
    ("Press A at home to enter your house: it lists the tactics and theorems you have unlocked.",
     "Press A at home to enter your house: it lists the tactics and theorems you have unlocked, and LEFT/RIGHT also lead to the tactic shop."),
    ("intro gives h, have and by_cases give h2.", "intro gives h, have and by_cases give h2, strong_induction gives ih."),
    ("Divisibility 280, Temple of Primes 320.",
     "Divisibility 280, Temple of Primes 320."
     "|TACTIC SHOP|The shop in your house sells extra tactics from Lean's Mathlib: constructor 40, exfalso 40, "
     "push_neg 100, norm_num 160, ring 400, exact? 500 and apply? 400 coins. Each goes on sale once the worlds "
     "whose lessons it would make trivial are complete (the shop says which). A bought tactic can be used in every "
     "level, and SELECT in the shop shows what it does. Shop tactics never count for style, and a proof that uses "
     "one earns no under-par bonus and no PERFECT."),
]:
    assert _a in HOWTO, _a
    HOWTO = HOWTO.replace(_a, _b)
# ---- shop building, automatic unlocking, perfect levels, step list, claude
for _a, _b in [
    (" (each still has to be unlocked with coins, and only after the worlds it builds on are complete)", ""),
    (" After the Tutorial, locked worlds (shown with a padlock) are unlocked with coins: walk to one and press A to unlock it. More advanced worlds cost more, and a world that needs a tactic you have not learned yet stays locked until you learn it.",
     " A world shown with a padlock opens by itself once the worlds it builds on are complete; walk to it and press A to see what it still needs."),
    (" Press A at home to enter your house: it lists the tactics and theorems you have unlocked, and LEFT/RIGHT also lead to the tactic shop.",
     " Press A at home to enter your house: it lists the tactics and theorems you have unlocked. The tactic shop is the building above your home."),
    ("Other open goals are listed below it.", "Below them is the list of steps you have taken so far, newest last."),
    ("UP/DOWN: scroll a long proof state", "UP/DOWN: scroll the proof state and the step list"),
    (" Prices: Addition 30, Implication 60, Multiplication 80, Algorithm 120, Power 150, Advanced Addition 150, Inequality 200, Advanced Multiplication 250, Divisibility 280, Temple of Primes 320.",
     " Coins are spent in the tactic shop. A finished level shows a check mark; a perfect one (within par and with full style marks) shows the check mark on a grey badge, also above its circle on the map, and a world whose levels are all perfect gets one on the world map."),
    ("The shop in your house sells extra tactics from Lean's Mathlib: constructor 40, exfalso 40, push_neg 100, norm_num 160, ring 400, exact? 500 and apply? 400 coins.",
     "The shop, the building above your home, sells extra tactics from Lean's Mathlib: constructor 40, exfalso 40, push_neg 100, norm_num 160, ring 400, exact? 500 and apply? 400 coins. And one more, made up for this game: claude, 999 coins, for those who have finished every other level. It proves any goal that can be proved."),
    ("Shop tactics never count for style, and a proof that uses one earns no under-par bonus and no PERFECT.",
     "A proof that uses a shop tactic gets no style marks, no under-par bonus and no PERFECT."),
]:
    assert _a in HOWTO, _a
    HOWTO = HOWTO.replace(_a, _b)
# ---- hints cost coins, the rooms of the house, medals, level statistics
for _a, _b in [
    ("press SELECT again for a hint", "press SELECT again for hints (5 coins each; a hint you have bought stays yours)"),
    ("it lists the tactics and theorems you have unlocked.",
     "walk through the left door to the library, where the two bookshelves list the tactics and theorems you have unlocked, or through the right one to the trophy room."),
    (" Coins are spent in the tactic shop.", " You start with 10 coins. Coins are spent in the tactic shop and on hints."),
    ("|TACTIC SHOP|",
     "|MEDALS|Complete a world and you receive its medal, which then hangs in the trophy room of your house. Press A in front of a medal, or of an empty place, to see that world's levels: which are done, your best number of steps, and par. The menu on a level map shows the same."
     "|TACTIC SHOP|"),
]:
    assert _a in HOWTO, _a
    HOWTO = HOWTO.replace(_a, _b)
# ---- the sea of clouds, the villa, no castles
_i, _j = HOWTO.index("The buildings are always there, but a road only appears"), HOWTO.index("A world shown with a padlock")
HOWTO = HOWTO[:_i] + ("The island lies under a sea of clouds. At first you see only your home and the Tutorial (the Villa Maria); "
    "the clouds draw back from a world once the worlds it builds on are complete. Roads run on into the clouds, "
    "to the places you have not reached yet. The tactic shop opens after the Tutorial, and somebody stands before the clouds that hide the sandbox: "
    "once you have proved everything else he opens it for coins. In each world the last level waits on a platform, before the trophy. Somebody stands at the entrance of every world: press A there for a hint about the world. Walk out of the door, or press B, to leave. Press the direction again while walking to run; keep it down to run on. ") + HOWTO[_j:]
for _a, _b in [
    ("The tactic shop is the building above your home.", "Once Addition World is complete, your dog Little Fermat lives in the hall; stand next to him and press A to pet him. The tactic shop is up the avenue from your home."),
    ("The shop, the building above your home, sells", "In the shop, up the avenue from your home, Alfons sells"),
    ("constructor 40, exfalso 40, push_neg 100, norm_num 160,", "assumption 20, constructor 40, exfalso 40, contradiction 40, obtain 80, push_neg 100, norm_num 160,"),
    (" (the shop says which)", ""),
    ("A proof that uses a shop tactic gets no style marks, no under-par bonus and no PERFECT.", "Five of them are automation: norm_num, ring, exact?, apply? and claude. A proof that uses one of these gets no style marks, no under-par bonus and no PERFECT. The others count like any tactic you have learned."),
    ("A finished level shows a check mark; a perfect one", "A perfect level earns 22 coins more. A finished level shows a check mark; a perfect one"),
    ("open the number builder. In the last two worlds it also offers ∣ (divides), prim (prime) and ! (factorial).",
     "open the builder. You build from the outside in: first the symbol, then its parts. After have : and by_cases it offers what a statement is made of, = ≠ ≤ → ∧ ∨ ¬ ∀ ∃ and False, and then numbers and variables. ∀ and ∃ bring a new variable with them. ¬ P is written P → False. In the last two worlds there are also | (divides), prime and ! (factorial). intro works on a goal ∀ x, too."),
    ("assumption 20, constructor 40,", "assumption 20, rwa 40, constructor 40,"),
    ("START there uses it with no inputs, A opens the term editor. ", "A uses it as it is, START adds inputs. "),
    ("For rw and nth_rewrite, LEFT/RIGHT puts a back arrow (rewrite right to left).", "For rw and nth_rewrite, LEFT/RIGHT puts a back arrow (rewrite right to left). In the Tutorial rw begins with rewriting only; the arrow, inputs and rewriting at a hypothesis come with the levels that explain them."),
    ("A fills the selected input: a number input", "START fills the selected input: a number input"),
    ("B clears inputs, START runs the tactic.", "B clears inputs, A runs the tactic."),
    ("UP/DOWN: scroll the proof state and the step list", "UP/DOWN: scroll a long context, or the steps below it if only they are too long; if both are, LEFT/RIGHT changes between them"),
]:
    assert _a in HOWTO, _a
    HOWTO = HOWTO.replace(_a, _b)
