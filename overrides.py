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
 'L1H1': [('Click on "Show more help!" if you need a hint.', 'Choose "Show more help" if you need a hint.')],
 'L2I': [(' Check out the "012" tab under "Theorems" on the right for this and other proofs.', '')],
 'L3I': [(' Type and then hit the space bar to get this arrow.', ' In the lemma list, press LEFT or RIGHT to get this arrow.')],
 'L6I': [(' Switch between the + (addition) and 012 (numerals) tabs under "Theorems" on the right to see which proofs you can rewrite.', '')],
 'L7C': [('|Optional extra: you can run this proof yourself. Switch the game into "Raw code" mode by clicking on the >_ button in the top left. You can now see your proof written as several lines of code. Move your cursor between lines to see the goal state at any point. Now cut and paste your code elsewhere if you want to save it, and paste the above proof in instead. Move your cursor around to investigate. When you\'ve finished, use the >_ menu again to move back into "Typewriter" mode.', ''),
         ('Click "Home" to go back to the overworld, and select Addition World', 'Go back to the world map and select Addition World'),
         ('nth_rewrite 2 [two_eq_succ_one] -- only change the second 2 to succ 1.', 'rw [two_eq_succ_one] -- only this one: the second 2 to succ 1.')],
 'L7I': [('If you only want to change one of them, say the 3rd one, then use nth_rewrite 3 [h].',
          'If you only want to change one of them, say the 3rd one, then pick it and choose "only this one".')],
 'L7H0': [('nth_rewrite 2 [two_eq_succ_one] is I think quicker than rw [two_eq_succ_one].',
           'rw [two_eq_succ_one] on only the second 2 is I think quicker than rewriting both.')],
 'L69H0': [('Reduce to the previous lemma with nth_rewrite 2 [← mul_one a] at h', 'Reduce to the previous lemma with rw [← mul_one a] at h, rewriting only the second a')],
 'L69C': [('nth_rewrite 2 [← mul_one a] at h', 'rw [← mul_one a] at h -- only the 2nd a')],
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
 'L38I': [('if you need help then click on "Show more help!".', 'if you need help then choose "Show more help".')],
 'L40I': [(' To learn about this result, click on it in the list of lemmas on the right.', ' To learn about this result, press SELECT on it in the list of lemmas.')],
 'L42C': [(' Click "Home" and decide your route.', '')],
 'L45C': [('nth_rewrite 2 [← zero_add y]', 'rw [← zero_add y] -- only the 2nd y'), (' If you want to inspect it, you can go into "Raw code" mode by clicking >_ in the top left and then just cut and paste the proof and move your cursor around it to see the hypotheses and goal at any given point (although you\'ll lose your own proof this way). Click >_ to get back to "Typewriter" mode.', '')],
 'L46H0': [('in the inventory', 'in the lemma list')],
 'L46H1': [('in the inventory', 'in the lemma list')],
 'L48C': [(' Click on "Home" to access it.', '')],
 'L52H0': [('cases {hxy} with a ha.', 'cases {hxy}.')],
 'L52H1': [('with cases {hyz} with b hb.', 'with cases {hyz}.')],
 'L55I': [(" You won't need to type it, but you can type it with or.", '')],
 'L55H0': [('cases {h} with hx hy.', 'cases {h}.')],
 'L56I': [('retry from the beginning and click on "Show more help!"', 'retry from the beginning and choose "Show more help".')],
 'L56H1': [('cases {hd} with h1 h2.', 'cases {hd}.')],
 'L56H2': [('cases {h2} with e he.', 'cases {h2}.')],
 'L56H3': [('cases {e} with a.', 'cases {e}.')],
 'L58C': [(' Type ⊢ with |-.', '')],
 'L59C': [(' Click on "Home" to access it.', '')],
 'L61H0': [('Click on "Show more help!" if you need hints.', 'Choose "Show more help" if you need hints.')],
 'L61H1': [('Start with intro hb.', 'Start with intro.')],
 'L62I': [(" Click on the tactic's name on the right to see what it does.", ' Look it up in Tactic help to see what it does.')],
 'L65H0': [(' (you can type ≠ with ne)', '')],
 'L65H3': [('cases h2 with h0 h1', 'cases h2')],
 'L75H2': [(' Look at the new lemmas and tactic available on the right.', ' Look at the new lemmas and tactic available.')],
 'L77C': [('by clicking on it in the top right.', 'in Tactic help.')],
 'D:TacticDoc:rw': [(' (changes Ys to Xs; get the back arrow by typing eft or .)', ' (changes Ys to Xs)'),
                    (' (changes Xs to Ys in two hypotheses and the goal; get the ⊢ symbol with |-.)', ' (changes Xs to Ys in two hypotheses and the goal)'),
                    ('look it up in the list of lemmas on the right.', 'look it up in the list of lemmas.'),
                    ('- nth_rewrite 2 [h] will change only the second X in the goal to Y.', '- choosing "only this one" will change only the chosen X in the goal to Y.'),
                    ('If you only want to change the 37th occurrence of X to Y then do nth_rewrite 37 [h].', 'If you only want to change one occurrence of X to Y, pick it and choose "only this one".')],
}

HOWTO = (
 "This is a Game Boy version of the Lean Natural Number Game (NNG4). The levels, texts and hints come from "
 "the original game; here is how the controls work."
 "|MAPS|You start at home. Walk along the road with the D-pad; the Tutorial sits right on it. Each other "
 "world is a circle at the end of a side path, next to a landmark; the circle is filled in once the world is "
 "complete. After the Tutorial, worlds are unlocked with coins: walk to a world and press A to buy it. More "
 "advanced worlds cost more. A enters a world or plays a level, and finished levels can be replayed. B goes "
 "back to the world map, SELECT shows the world's introduction, START opens the menu."
 "|PROOF SCREEN|The top shows your variables, hypotheses and the goal (after the turnstile). "
 "Other open goals are listed below it.\nA: tactic menu\nB: undo last tactic\nSELECT: help (the level's text); "
 "press SELECT again for a hint\nSTART: menu (tactic help, restart, back to map)\nUP/DOWN: scroll a long proof state"
 "|LEMMAS|When a tactic needs a hypothesis or lemma, a list appears with the statement shown below it. "
 "SELECT shows the lemma's documentation. For rw, LEFT/RIGHT puts a back arrow (rewrite right to left)."
 "|CHOOSING WHERE|When rw has several spots, move the highlight with LEFT/RIGHT. UP/DOWN switches between "
 "rewriting every copy of that term (like Lean's rw) and only this one. This replaces giving explicit inputs "
 "like rw [add_zero c], and nth_rewrite. If there are hypotheses you are asked where to rewrite (the goal, or "
 "at a hypothesis)."
 "|DIFFERENCES|For readability on the Game Boy, succ is written S and the number 37 is written 7. "
 "When there are several goals only the current one is shown, with Goal 1/2 at the top."
 "|TYPING TERMS|use, have, and missing inputs open a term builder. Add symbols in prefix order: "
 "for a + b choose +, then a, then b. B deletes, START finishes."
 "|NAMES|New names are chosen for you: induction n gives d and hd, cases h : a ≤ b gives c and hc, "
 "intro gives h, have gives h2."
 "|COINS|Finishing a level earns coins: more for harder levels, and the most when your proof is as short as "
 "the official solution (par). Replay a level to improve your best and earn the difference. Prices: Addition 30, "
 "Implication 60, Multiplication 80, Algorithm 120, Power 150, Advanced Addition 150, ≤ 200, Advanced "
 "Multiplication 250."
)
