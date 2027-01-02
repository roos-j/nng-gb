# Instructions from the user

Every instruction given to an agent (Claude or Codex) for this project, in the agent's words, with US Eastern date and time.
Times marked ~ are estimates. Instructions before 2026-12-06 08:10 come from earlier parts of the conversation whose
exact wording was not kept; they are summarized.

## Standing rules

- **2026-12-06 19:44** — Keep one commit per prompt that changes project files (none for brainstorms or questions);
  each commit includes the prompt record and the changes for it.
- **2026-12-06 19:44** — Keep this file: record every instruction, past and future, in the agent's words with an
  Eastern timestamp.
- **2026-12-06 19:44** — Every commit is authored by the user, co-authored by the agent that did the work, and has a one-line message
  `[agent] TEXT` of at most 150 columns. Use `[claude]` or `[codex]` to match the agent (Claude or Codex). Record these general rules in AGENTS.md and CLAUDE.md.

## History

- **2026-12-05 ~08:20** — Make Lean's Natural Number Game playable on a Game Boy.
- **2026-12-05 ~08:55** — Port the whole NNG4: all worlds, levels, texts, hints and docs, tactics behaving as in Lean.
- **2026-12-05 ~10:30** — Make it playable in a browser.
- **2026-12-05 ~11:15** — World map to walk around, coins that unlock worlds, a house showing what is unlocked, saves.
- **2026-12-05 ~12:59** — exact/apply/rw/have take real Lean terms.
- **2026-12-05 ~15:35** — Add a sandbox for writing real Lean 4 on the Game Boy (kernel, elaborator, tactics).
- **2026-12-05 ~16:55** — Run the sandbox on the Game Boy with an editor and saved files.
- **2026-12-06 ~08:10** — Name the new world Divisibility World; build it and the prime world, ending with the
  infinitude of primes. Write the LittleFermat sandbox file and make it check as fast as possible.
- **2026-12-06 ~10:00** — Add a "style" coin category: full coins only if the level used the features it teaches
  (e.g. a backward rw in the backward-rw level), never a required order. Show par after the step count to free a line.
  After the tutorial only Addition, Multiplication and Power are reachable; buildings are always visible, the paths
  are what gets revealed. Put the sandbox lower, after the tutorial, visible once Addition is complete.
  Fix every text line that is too long (abbreviate or wrap).
- **2026-12-06 ~10:50** — A tactic, once unlocked, is usable in every level.
- **2026-12-06 ~11:00** — The term builder offers every hypothesis in context (e.g. h after picking succ_inj).
  The map's bottom line always shows coins and levels done/total, without button help. The level-complete screen shows
  earned coins as previous + new with the new part animated. Award 5 bonus coins per step under par.
- **2026-12-06 ~11:15** — Every imported sandbox file must be readable (LittleFermat imports Arith); put the basic
  library files in a Basic folder.
- **2026-12-06 ~11:30** — Brainstorm a better map layout (snake-like main path, side paths); suggestions only.
- **2026-12-06 ~12:00** — Power World no longer depends on Implication. The snake must grow downwards; the sandbox
  sits below the tutorial. Show the layout again.
- **2026-12-06 ~12:25** — Remove the castle and build the snake layout. Put a locked door on the road after Inequality
  while Multiplication is unfinished; walking to it shows a hint. When it opens, the paths to the last three worlds
  appear (they still cost coins).
- **2026-12-06 ~12:50** — Propose a wider layout so walking isn't cramped at the screen edge; plan only.
- **2026-12-06 ~13:00** — Use layout B; load buildings early enough that they are ready when they scroll in.
- **2026-12-06 ~13:20** — The prime world's landmark shows "p", and the world is called Temple of Primes in the game.
- **2026-12-06 ~13:40** — Level-complete screen: center the tip between its neighbours and call it "Style tip"; hide
  "SEL: read" when there is nothing to read. Style only checks what the help or hints explicitly ask for. Map: roads
  are visible at once (not the circles); after a level the next circle appears and the hero walks to it. Call the ≠
  level "not equal" and the ≤ world Inequality World. No trailing periods in level names. UP/DOWN page through help.
  The home theorem list shows only theorems proved by the player.
- **2026-12-06 ~14:30** — Brainstorm features (theorem slots, tactics and bonus theorems bought with coins); no building.
- **2026-12-06 ~15:00** — Explore how feasible automation tactics are, and Bertrand's postulate as a sandbox challenge.
- **2026-12-06 ~16:00** — Build the tactic shop with all suggested tactics except omega and linarith, each locked until
  the levels it would trivialize are done. strong_induction becomes part of the core prime-world development.
- **2026-12-06 19:17** — Make norm_num as close to Mathlib's as possible; trivializing is fine since it comes after Algorithm.
- **2026-12-06 19:18** — Double the shop price of the automation tactics.
- **2026-12-06 19:39** — Make a git repository.
- **2026-12-06 19:44** — Rebuild the git history as one commit per file-changing prompt with fitting timestamps (rough
  reconstruction is fine); add this file, AGENTS.md and CLAUDE.md with the standing rules above.
- **2026-12-06 20:00** — Leave the published web player's title as it is. In levels, list the steps taken so far below
  the hypotheses and goal, scrolling sensibly. Any shop tactic in a proof means zero style marks. Draw multiplication as
  a centered dot. A locked shop item names the latest world still needed. The shop becomes its own building on the map.
  Add a joke tactic "claude": 999 coins, for sale once every level except FLT is done, finishes any built-in level in one
  step (not in the sandbox or custom theorems), no under-par bonus and zero style; it is the only way to prove FLT. Rewrite
  the FLT level text: no "you finished the game" congratulations; say FLT was proved in Lean by Claude in September 2026
  and hint at the shop. Worlds are no longer bought: they open when their prerequisites are complete. A perfect level
  (within par, full style) gets a double check mark (as in Lean's VS Code extension) in its HUD and above its circle on the
  map; a world whose levels are all perfect gets one beside its circle on the world map.
- **2026-12-06 20:01** — Send the most recent ROM before continuing.
- **2026-12-06 21:51** — Draw the double check as two overlapping checks, the second shifted a few pixels up and left,
  about the size of a single check, not side by side.
- **2026-12-06 22:46** — The two checks of the double check must not overlap (keep them compact, the second above-left).
- **2026-12-06 22:51** — The two checks should nest like spoons: as close as possible without touching.
- **2026-12-06 22:52** — Fix the stutter when walking up the world map and the slower world map loading.
- **2026-12-06 23:13** — Audit everything for bugs, inefficiencies and performance problems, and make sure the Lean side stays
  fully accurate and correct.
- **2026-12-07 07:34** — Number the builds: the number goes into the ROM's file name and onto the title screen.
- **2026-12-07 07:35** — Don't start at 1: work out which number the build should have by now (32: the 29 web player
  releases plus the builds handed over before it existed, counted as 2, plus this one).
- **2026-12-07 07:41** — Say in the texts that the claude tactic is made up for this game, and describe it as proving any
  goal that can be proved. It still just closes the goal; the texts don't say so.
- **2026-12-07 07:46** — The shop's short line for claude drops "(Made up for this game.)"; only its documentation says it.
- **2026-12-07 07:52** — Entering a level: the hero strikes a "let's go" pose (arms up, a little hop) with a "let's go"
  jingle. Coin gain on the level-clear screen: one quick bling per coin, each moving one coin from the gain to the total
  (9 + 3, 10 + 2, 11 + 1, 12; no "+ 0"). Boss music in the last level of every world. On the world map the hero walks on
  through bends and junctions with only one way on, and through the door once it is open. More varied music: every world's
  level map gets its own theme; the title (and file select) music stays as it is.
- **2026-12-07 08:44** — The "let's go" pose no longer hops. The file select screen is reworked after the attached
  screenshot, in our style: a "PICK A FILE" title board between checkered bands, files 1-3 on the left (number badge,
  name, cursor), a checkered card on the right with the hero marking time and the chosen file's name, levels, coins and
  worlds, and COPY and ERASE buttons below (copy is new; SELECT still erases).
- **2026-12-07 09:13** — Remove the COPY and ERASE buttons (and copying); erase goes back to the bottom bar (SELECT).
  Replace the checkered border: propose three sleek, thin, elegant window borders, without building.
- **2026-12-07 09:15** — More subtle and sophisticated, using the Game Boy's grey shades: five proposals.
- **2026-12-07 10:01** — Use proposal 4, the fine double rule (a dark-grey outer line and a light-grey inner line, 1 px
  apart), as the one window border throughout the game: the file select title and card, the erase dialog, the title
  screen, name entry, the menus, the level-clear card, the shop list, the locked door and the warning screen.
- **2026-12-07 10:31** — Make the cover's blackboard N nicer; proposals first (3, then 5 more).
- **2026-12-07 10:47** — Replicate LaTeX's actual blackboard-bold N (\mathbb{N}, the msbm10 glyph), using the grey
  shades. Five proposals were rendered from the real font.
- **2026-12-07 12:38** — Use proposal 5: the \mathbb{N} in chalk on a small blackboard. Remove "Game Boy Edition" from
  the cover.
- **2026-12-07 15:38** — Redesign Inequality World's look to be more appealing; three proposals first.
- **2026-12-07 18:02** — No staircases; three new proposals, keeping the order of the levels the same.
- **2026-12-07 18:24** — Build proposal B: a starlit night. The level map's ground is a dark night sky with stars and
  lanterns and a pale lit road; the landmark is an observatory with its telescope out (on the world map too); the
  level map gets night-sky versions of the observatory and the boss castle. The road and level order are unchanged.
- **2026-12-07 20:58** — Cloning the bundle fails on Windows ("invalid path sandbox/aux.py": AUX is a reserved name
  there). sandbox/aux.py is renamed to sandbox/auxdefs.py throughout the history (every commit rewritten, with its
  imports and mentions), so every commit checks out on Windows; no other path in the history is reserved or clashes.
- **2026-12-22 17:42** — Hints cost 5 coins, each bought separately and kept for good. Tighter spacing so that longer
  lines fit (formulas are now drawn as proportional text). The double check mark on the maps takes on the background of
  every world. File select: the name stands to the right of the number. Completing a world earns its medal, each with
  its own design. The hero's house is now walked through: a library (the tactics and theorems lists) and a trophy room
  with the medals; opening a world there shows its levels with completion, best number of steps and par.
- **2026-12-22 17:42** — Then hunt thoroughly for bugs and speed up everything the player waits for, above all the
  loading screens, and report other possible issues.
- **2026-12-22 19:19** — Every file starts with 10 coins. Rethink the visual design from scratch in one consistent,
  appealing style with higher production value: a tileset for the world map and one for each world, and the same style
  for the rooms and every dialog. (Done as one art kit with one light direction, a hand-drawn font, button icons, and
  the same title bar, footer bar and window border on every screen.)
- **2026-12-23 06:34** — New world map (layout "The avenue", chosen from stills): the island lies under clouds; at first
  only the player's house and the Tutorial are visible, the shop and Addition appear after the Tutorial, each other world
  once the worlds it builds on are complete, and the sandbox only when every world is complete. Roads are visible until
  they run under the clouds; circles mark only places one can enter, not crossings. The Tutorial's building reads "Villa
  Maria". Uncovering is animated: the camera goes there, the clouds draw back, and a message presents the place. Inside
  the worlds the castles are gone; the last ("boss") level is set apart visually instead (a platform with a trophy and
  braziers, a spiked ring around the circle). Feature ideas are proposed in the chat only, not built.
- **2026-12-23 07:31** — One person lives in each world, fitting its mathematical theme, with a short, slightly comical
  name after a relevant historical mathematician; a variety of characters, not all professors. The Tutorial's is Prof.
  Zorn. Diagonal movement must never exist, neither in the house nor anywhere else. The player has a pet dog in the house
  with a funny mathematical name (Fermutt) that makes mathematical dog noises.
- **2026-12-23 09:56** — Inside a world:
  - A level map looks like the inside of the building one entered, never like outdoors (no plants). One comes in by a door
    in the front wall and can walk out of it, back to the world map. Each world keeps one theme, which its inhabitant and
    building match: Tutorial school, Addition hospital, Multiplication mill, Algorithm computers (without gears), and
    Power dojo, Implication railway station, Advanced Addition castle, Inequality observatory, Advanced Multiplication
    laboratory, Divisibility bakery, Primes temple.
  - The hero stops right in front of the inhabitant. They stand there and give basic hints about their world on request;
    only Prof. Zorn introduces himself. No jokes and no joke names.
  - World map: always stop at crossings, without a caption. One can walk towards any closed road and is led back without
    an explanation. A man blocks the first closed road and says only that it is closed. Entering a building is a walk
    through its door, by A or by pressing up.
  - The bottom line uses a smaller font with no gap above it; the level count is flush right without "Lvls".
  - A perfect level has the normal check mark, emphasized (on a dark badge), instead of a double one.
  - The house: walk out of rooms through the door. A trophy's label shows only once its world is on the map. The dog is
    called Little Fermat and only barks, formulas and fragments of Fermat's little theorem; petting him five times in one
    visit earns 5 coins, once.
  - Ideas for the shop (tactics and others, no decoration) are proposed in the chat only, not built.
- **2026-12-23 11:04** — Build 45:
  - The maps' bottom lines and panels use the normal font again.
  - `have :` and `by_cases` accept every statement the engine knows: →, ∧, ∨, ¬, False, ∀ and ∃ besides = ≠ ≤ | prime. No `fun`.
    Tactics must stay sound for such statements.
  - A man stands before the clouds that hide the sandbox. Before the game is complete he says that it has to be completed first to
    push Game Boy Lean to its full potential; afterwards he opens the sandbox for a price that needs a reasonable number of
    bonus coins even after buying the tactics and a few hints. Once paid he walks away. A sandbox that is already open stays open.
  - Missing introduction and elimination tactics for the shop are proposed in the chat only, not built.
- **2026-12-23 17:30** — Build 46:
  - `decide` fails with a message when it cannot settle the goal, and does not count as a step.
  - Power World is complete, and its medal won, only with Fermat's Last Theorem. No other place, tactic or purchase depends on that
    level. When only it is left, the inhabitant of Power World hints at Claude, if asked.
  - Everything there is to buy (shop, sandbox, all hints) must be payable, in any order. A perfect level earns 20 coins more; the
    sandbox costs 600.
  - The screens after a level say everything once: steps, style, coins, and at most one remark.
  - Alfons the shopkeeper greets, names prices, sells; he is overconfident**********************************************, which he
    mentions when `claude` is bought. His face is an original drawing.
  - The dog moves into the house once Fermat's Last Theorem is proved. The Power medal shows a speech bubble with the box that ends
    a proof.
  - The proposed shop tactics are evaluated in the chat, not built.
- **2026-12-23 18:20** — Build 47:
  - No flashes of wrong tiles when the screen changes, neither on leaving the house nor anywhere else.
  - The dog's basket is labelled Little Fermat. The dog and his basket appear once Addition World is complete; petting him five
    times in one visit earns 20 coins, once.
  - Every talk begins with the speaker's name. Prof. Zorn becomes Prof. van Zorn: respectable, proper and knowledgeable, in looks
    and words.
  - New in the shop: `assumption`, `contradiction`, `obtain`. Only the automation (`norm_num`, `ring`, `exact?`, `apply?`, `claude`)
    costs style marks and bonus; the other shop tactics count like learned ones.
  - A locked tactic in the shop shows its name and nothing else; asked about it, Alfons says something vague in his own manner.
- **2026-12-23 18:55** — Build 48:
  - The help inside a level is told by the person of its world, with portrait and name, on most of the screen. Hints are offered,
    sold and refused in a talk with that person.
  - Everybody has a name and a manner of their own, in the spirit of their place, short, never simply a mathematician's name and
    never a pun: Prof. van Zorn (helpful, wise teacher), Nurse Gale, Old George, Sensei (calm master, enthusiastic about proofs
    that a computer has checked), Mr. Carroll, Sir Axel, Master Tom, Dr. Appleby, Miss Byron, Chef Etienne, The Oracle; Leo at
    the road block, Herr K. before the sandbox.
  - Alfons: ***************************************************************************************************
- **2026-12-23 19:22** — Sensei's hint before Fermat's Last Theorem **********************************************************
  ****************************************************************************************************************************
- **2026-12-23 20:29** — Build 49, as worked out in a discussion:
  - A new cast with new portraits and figures: Prof. van Zorn, Dr. Rieux, Der Müller, Sensei, The Count, Lionheart, Lord of
    Epsilon, Merlin, Thane, Max Pain, Octavia; Sir Bors at the road block, Herr K. before the sandbox, Alfons in the shop.
    Each speaks in full sentences and in a manner of their own; hints, some mystery, no repetition************************.
  - Once a world is complete its person tells an anecdote instead of the hints.
  - No "too few coins" messages anywhere: the coins are on the screen, and A does nothing but make the error sound.
  - The game's original help texts stay as they are.
- **2026-12-24 13:15** — Build 50: sound, first meetings, a cheat file.
  - Doors open and close audibly instead of the warp sound, in worlds, house, shop and sandbox.
  - All music is new. Every place has a tune of its own (title, files, map, eleven worlds, house, library, trophy room, shop, sandbox), slow
    and long enough to stay in the background, in three voices. The counting motif (1 2 3 5) runs through title, map, house and
    jingles. In a level its world's tune plays slower and thinner; a world's last level has the dramatic boss theme.
  - The two who block a road (Sir Bors, Herr K.) are walked up to and speak only when spoken to with A.
  - The first talk with a world's person is the whole explanation of the world (as with SELECT, which stays); afterwards as before.
  - The second save file, made ready as "Cheat", starts from the beginning; A B A B wins the level one is in, or on whose
    circle one stands (at once), with the coins of a perfect proof.
  - The reversed direction of `rw` is forgotten when a level begins.
- **2026-12-24 13:41** — Build 51: style that follows the text, and a results screen in steps.
  - All levels were read again for explicit instructions. New rules: Precision rewriting (first `add_zero c`), rewriting backwards
    (only backwards), add_mul (no induction), Arguing backwards (nothing at the hypothesis), add_left_comm (no simp); induction
    now counts in succ_add, add_assoc and dvd_fact, decide in "decide again". Nothing is asked where the text leaves the choice.
  - Every error message fits on one line.
  - Results: jingle, steps, style, coins, each with a sound that depends on how good it is; then PERFECT, then new theorems and
    tactics with their own sound. A skips to the end of the counting.
  - No "Help" in the level's menu (SELECT has it). The badge of a perfect level is grey everywhere.
  - One line of the request ("after a level is complete") was cut off; nothing was done for it.
- **2026-12-24 19:30** — Build 52: controls, glitches, a new tactic.
  - `rw` begins plain; going backwards, inputs, and rewriting at a hypothesis come with the levels that explain them, all of it after the
    Tutorial. Induction asks for "generalizing" only from the level that needs it.
  - In rw, exact, apply and the like A runs the tactic and START adds inputs (the first one is asked for at once).
  - No more glitches in the levels: text cells were read through the wrong half of the tile memory while the layout changed, and
    the music delayed the switch in the middle of the picture.
  - Shop: `rwa` (40 coins), rw and then assumption, both or nothing.
  - The proof view has two windows: the context, and the steps, which follow the newest one. The pad scrolls the context, or the steps if only
    they move; left and right change windows if both do.
  - Texts told by a person appear letter by letter, with the name at the very beginning only; a button shows the rest.
  - "New:" in the results; best/par after the coins of a level; a new world without its number of levels, its sparkles once; long
    medal names on two lines.
  - One always enters a world by the door. The direction pressed twice makes the hero run; held down, on past the next levels.
- **2026-12-25 04:55** — Build 53: a menu over the map, settings, news from the shop.
  - What people say fills the page before one has to press A. An introduction that would need a second page for a few words leaves out the greeting.
  - START on the world map opens a panel over the map, with the hero still in sight: Resume, Library, About, the player's name (the file at
    a glance), Settings, Save & quit.
  - Settings, for all files: music on/off; font size normal/small (proofs and long texts); animations normal/skip (walks, fades, clouds,
    panels, typed texts, results).
  - More tactics in the shop: the camera goes there, "New tactics available for purchase".
  - The shop shows what is for sale and the next batch of locked tactics only.
  - About begins with what the game is an adaptation of and ends with the credits of the original. "How to play" is gone.
- **2026-12-25 05:41** — Build 54: a palace, new faces, inputs with the context in view.
  - The hero walks again on the file screen (his picture and palette were not loaded there), in the middle of the card, without "FILE 1".
  - Implication World is the Count's palace, outside and inside; its tune lost the wheels on the rails. The Count is a nobleman: new lines, an
    ermine collar and the star of an order.
  - Prof. van Zorn has neither beard nor glasses, Der Müller no beard.
  - Choosing inputs (exact, apply, rw): the builder stays in view with the context below what the term proves; the list at the bottom offers the
    hypotheses, a theorem, or _. The number builder shows the context, too.
- **2026-12-25 14:55-16:34** — Plan for the next build (decided, not built yet):
  - Prime: `prime p` is 2 ≤ p and every divisor of p is 1 or p. `constructor` and `cases` open a definition, `tauto` does not.
  - Temple of Primes, 7 levels: 57 is not prime; p ∣ q makes p = q for primes; 2 is prime; a·b is not prime for a, b ≠ 1; prime or
    composite (sub-boss); every n ≥ 2 has a prime factor (strong induction); Euclid's theorem (boss).
  - Divisibility World, 12 levels: without 1 ∣ a; new 0 ∣ a → a = 0; `dvd_bounds` (1 ≤ a ∧ a ≤ b) in place of `le_of_dvd`; the two
    factorial levels move here, to the end.
  - Inequality World, 13 levels: `<` at the end, with a < S a, and a ≤ b → a < b ∨ a = b. No other new levels there.
  - Advanced Multiplication World: new level 10, `mul_le_left_cancel`; its text names Lean's own name for it.
  - Advanced Addition World: a new last level, a + b = 0 → a = 0 ∧ b = 0, teaches `constructor`, which leaves the shop. No boss there.
  - Implication World: one sentence says that the opposite of X is also written ¬ X. No extra level for "not", no logic world.
  - Only the levels the original calls a boss look and sound like one, and our own bosses.
  - `decide` computes factorials. The help pages of `decide` and `rw` say in a small comment how real Lean differs (no word on factorials);
    `rw` keeps taking one theorem at a time.
  - Copying while typing a statement or a number: SELECT lists the goal and the hypotheses; in the chosen one the pad walks the syntax tree
    (down: into it, first the leftmost part, later the one we came from; up: the real parent; left, right: all parts of a chain). The whole
    expression stays, the selection is inverted. A takes it, or says briefly why it does not fit; B goes back to the list, then out; SELECT
    is a short help.
  - `tauto` must not be stronger than the original's: logic, and that different numerals are different; no arithmetic, nothing about ≤.
  - Not in the next build, a plan for later: a root world after the Temple, seriously hard. Final boss: the root of a whole number is whole or
    irrational; the irrationality of √2 is a level of its own. The place is a Greek amphitheater, its person Hippasus, who says that he was
    drowned for this.
- **2026-12-25 16:53** — Build 55: the decided plan above is built, and with it:
  - The menu over the map stays in place: the camera does not move, it may cover the hero. The same menu opens inside the worlds and in the house.
  - `claude` on Fermat's Last Theorem counts as perfect; it is the only intended solution.
  - The small font was too small: it is bigger now, and the setting holds for every text of the game, not only in the levels.
  - The shop no longer says "Yours: use anywhere".
  - The Power medal shows an icon for Claude (a little machine of our own design, not the logo).
  - No step numbers before the lines of a proof.
  - The builder is done by itself as soon as no gap is left.
- **2026-12-26 04:16-04:31** — Build 56: a real `simp`.
  - `simp` rewrites as in Lean, with several theorems and hypotheses, forwards or backwards, at the goal or at a hypothesis. The list marks what is
    chosen (A), left and right turn it, START runs. `simp_add` is `simp` with the original's three theorems.
  - No theorems are marked for `simp` beyond the original's. `rw` keeps taking one theorem.
  - It need not be the same as Lean's in every corner, only in what is typical within the game; it must run fast on the Game Boy.
- **2026-12-26 05:06-09:04** — Build 57: scores, stars, new coins, simp packs.
  - A proof has a score from 1 to 100 (no percent sign): up to half of it for the steps (par / steps, never more than 1), up to half for the
    style marks; rounded down, but never 0. 100 needs both. The score takes the place of the check marks: in a level's disc (100: the badge), in the
    lists, and as the average of a world or a file.
  - The results screen: the big number, a bar that fills with the steps and with each style dot, the old best marked below it; then the coins;
    then the person of the world with the hint and after it what is new, without a name, in the same font as the rest. Under par with full style:
    a light runs along the bar and over the number, with small sparkles; the same light runs over the number of steps from the start of the screen. No text for
    that, no glow, and nothing of it when a style mark is missing.
  - Stars show how hard a level is, 1 to 5, set by hand (`stars.py`). Only the level's own stars are drawn, never empty ones.
  - Coins: 10 per star at a score of 100, else the share; 5 per step under par, only with full style. The 22 for a perfect level are gone.
  - Prices are about half: claude 666 (it stays very expensive), norm_num 100, simp packs 50 and 30, a hint 5. Coins may be somewhat tight, not too tight.
    No other price changes for now.
  - The shop sells "Simp pack 1" (multiplication and ≤, once Advanced Multiplication opens) and "Simp pack 2" (divisibility, after Divisibility
    World). The description gives examples, not the list. Lemmas join as they are proved. What is for sale only later is shown as ?????.
  - In the worlds before Algorithm World simp, simp_add, decide, tauto and trivial are automation: no style marks.
- **2026-12-26 09:19-11:16** — Build 58: Algorithm World becomes optional:
  - No world requires it, the Temple of Primes neither. It lies at the end of a short side road; the main road forks before it, north to Advanced Addition.
  - The first level of the Temple says that `decide` is needed and where it is taught. What is proved in Algorithm World can be used everywhere after Implication World.
  - The save screen must react at once. The letters at the bottom must be whole after the results screen.
  - Where there is no hint for the position, the hint button is not offered. The coins stay visible on the page of a hint that was bought.
- **2026-12-26 12:35-13:07** — Build 59: an inventory, in the library:
  - Tactics and theorems can be equipped or put away, without limits, only to keep the lists short. Everything is equipped at first.
  - The library lists all theorems that are available, also those that come for free, grouped by world; a world without any is not shown. Tactics are not grouped.
  - A world has a switch of its own. Equipping it unfolds it, putting it away folds it up; the marks of its theorems are kept. New theorems of a world that is off stay hidden, too.
  - In a level the lists end with "More..." when something is put away. The world's own theorems always count as equipped there. simp does not care about any of this.
  - "Library" replaces "Tactic help" in the level menu and shows the same screen.
  - simp's screen: the number of theorems at the right edge without brackets, A runs, START adds.
  - The reference proofs may use Algorithm World as before (no changed pars). No crash when there is nothing to choose from (simp in the first level).
  - No "after Lean's NNG4" on the title screen.
- **2026-12-26 14:43-15:17** — Build 60:
  - The average score is written with a percent sign and without a badge. The circles of the levels show a check mark again, not the score.
  - A perfect level, or a world with nothing but perfect levels, has a black disc with a white check mark (chosen from three proposals).
  - Standing on a level: its number and name; below the stars and the score, without percent, and flush right A and SELECT. No best steps and par, no B. At a world's entrance A and SELECT, too.
  - The book on the table in the library opens the definitions; the room looks as before. The definitions are listed without the word "definition", and the note on typing the divisibility sign is gone.
  - The trophy room's lists must not write over themselves: a very long title, and worlds with more levels than fit.
  - The font size belongs to a save, not to all of them; the title screen and the file picker always use the normal font.
- **2026-12-26 15:44-17:44** — Build 61:
  - Three people look different, as a figure and in the dialogues: Der Müller has grey hair, thin round glasses and an apron; Sensei is bald,********************** a karate uniform**************; The Count wears a powdered wig and is no longer young. All others stay.
  - The results screen has no face and no comment any more: below a line only what is missing for full style and what is new. The closing text of a level is still told on SELECT.
  - Its bar fills in one go, by a pixel in every frame; the steps are counted and the style marks fill up on the way.
  - "Try without automation" instead of "Automation gives no style marks."
  - The settings have no sample formula. The definitions are listed as a+b, a*b, a≤b and so on instead of the bare symbols.
- **2026-12-26 18:35-19:43** — Build 62: what the user met while playing on to Algorithm World.
  - The shop asks for fewer worlds, without naming those that the others build on anyway; simp pack 2 needs Algorithm World as well. It does not say which worlds are missing.
  - Proofs in the texts can be played as they are: one theorem per rw, one place at a time.
  - "PERFECT+!" for a perfect proof under par, and a tiny plus at the 100 of such a level on the map.
  - A results line said "use xyzzy" where it meant rw with ←.
  - Pars: Tutorial 8 is 6. Algorithm 7 is 2, and its text explains contrapose instead of two hints.
  - Herr K. says one line at a time, a random one of a set, never the same twice in a row.
  - Alfons' talk has a free line above the keys, whose bar stays while he talks. Asked about a tactic that is bought he says so.
  - Nothing of ours stands in front of the help texts and hints any more.
  - Listings of real Lean are always in the small font, with their indentation.
  - Inequality 12 is called lt_succ_self, like its theorem ("adv add 12" was taken to mean this one).
  - The builder's "proves" gives a quantifier another letter when an input uses the same one.
  - Advanced Multiplication World ends with its two hardest levels; mul_right_eq_self comes before them, with a proof of its own (par 12, three stars). Save format NGBB, older files are converted.
  - Only discussed: theorems of later levels in old worlds, bonus levels, shorter lists.
- **2026-12-27 02:09-02:43** — For the next build (no numbered build yet):
  - Advanced Multiplication World has the original's ten levels in the original's order again: mul_left_cancel, then mul_right_eq_self in two steps.
  - Our own mul_le_left_cancel is out of the game; it waits in `drafts/root_world` for a Root World. 101 levels, save format NGBC; older files are
    converted, and coins and hints of that level are not lost.
  - Decided, not built: theorems that no later world needs retire silently on leaving a completed world; no later theorems in old worlds.
- **2026-12-27 02:34-03:11** — Build 63, with the changes to Advanced Multiplication World above:
  - Theorems retire: 45 of them are put away, a few at a time, when a complete world is left for the first time. No message.
  - Tactics retire: nth_rewrite after Addition; assumption, contradiction and exfalso after Advanced Multiplication (tauto); simp_add, trivial and contrapose after Algorithm World.
  - Nothing happens for worlds that were complete before this build; that is still to be decided.
  - exact? and apply? are the first entry, "? search", in the list of theorems for exact and apply. They cost no style marks, and are for sale after Algorithm World.
  - ring is for sale after Power World, Fermat's Last Theorem or not; the map shows it when one leaves the world.
- **2026-12-27 03:31-03:57** — Build 64: the tactic list has 17 rows instead of up to 34.
  - Left and right on a row choose among its variants: rw, rwa, nth_rewrite; induction, strong_induction; exact, exact?, assumption; apply, apply?; cases, obtain, by_cases;
    left, right; tauto, decide, contradiction, exfalso, trivial; simp, simp_add, norm_num, ring; contrapose, push_neg. The others are alone.
  - A level that brings a new tactic begins with it. Otherwise a row keeps the last choice until the level ends.
  - exact? and apply? are variants now, no longer an entry in the list of theorems.
  - Tactics do not retire any more; those that build 63 had put away are back.
  - Older files catch up: the theorems of worlds that are complete already retire when the file is loaded. Save format NGBD.
  - Only considered: simpa for the shop.
- **2026-12-27 04:42-05:24** — Build 65: more life on the island.
  - The dog: when one leaves Addition World complete, he comes along the road, barks and runs on to the house.
  - Claude: a small speech bubble that has come to life. It comes once when the Temple of Primes is complete, congratulates and goes ahead to the shop. `claude` is for sale from
    then on (before: once every other level was done).
  - Gregor, who trains models and does not sleep, blocks the road to Advanced Multiplication World and hints at what is missing (Multiplication World or Inequality World). When the road
    is open he stands beside it and has three things to say.
  - Herr K. has new lines, seven while one has to wait, two for his fee, one for afterwards.
  - Twelve trees are gone from the map to make room for the new people's tiles.
- **2026-12-27 06:37-07:04** — Build 66: more room for Gregor, visitors on the road.
  - Advanced Addition World and Inequality World moved three places to the west: a long straight road leads to Advanced Multiplication World. Gregor stands in its middle; while he
    blocks it, the hero walks up to him, and later he stands beside it.
  - The dog and Claude are already standing on the road when the hero comes back to the map, and leave along it: the dog down towards the house, Claude to the east.
  - Eight more trees are gone, and the forest is all pines and dead trees, to stay within video memory.
  - Claude's figure stays the speech bubble.
  - Noted for the project: old saves may break, the game is not released yet. (The save format did not change this time.)
- **2026-12-27 07:21-07:26** — Build 67: all texts as files for editing.
  - `texts/`: seven text files with every word of the game, two from the original (levels, library), five written for this game (levels, library, dialogues, screens, sandbox). What is
    original is found by comparing with the untouched source; whole sentences added to an original text are noted there.
  - `texts.py` writes them and takes edited copies back; every release writes them anew.
  - The dog leaves at walking speed.
- **2026-12-27 12:08-16:51** — Build 68: a new title screen, syntax highlighting, inputs as chosen.
  - The title screen, after many drafts as pictures: Lean code scrolls upwards at one steady speed from the start; after about a second clouds bring down the blackboard N and the title in
    small capitals like Computer Modern's. No shade under the clouds; the black bar with PRESS START is one line taller than the text. The build number is small, in the top right corner.
  - Syntax highlighting in the proofs, the variant "goal first": the names of the hypotheses, the goal and the tactics are black, what the hypotheses say and what a tactic is given is grey.
    A setting switches it off; it is on by default.
  - The builder of terms for exact, apply, rw: an input is exactly what was chosen, also a hypothesis where a number belongs (running it is an error then). The placeholder _ is an entry of its own in
    every list of inputs.
- **2026-12-27 17:44-18:22** — Build 69: classical music throughout, a new way into the levels, par from the proofs the texts show.
  - The whole music is redone with well-known classical pieces that are free to use, softly struck and fading, without long notes. Title: Pachelbel's Canon; files: Bach's first prelude;
    island: Grieg, Morning Mood; house, library, trophy room: Mozart's K. 545, Bach's first cello suite, Mussorgsky's Promenade; shop: Bizet's Habanera; sandbox: Bach's first invention.
  - The worlds: Minuet in G (Tutorial), Brahms' cradle song (Addition), The Moldau (Multiplication), Sakura (Power), A Little Night Music (Implication), Handel's Sarabande (Advanced Addition),
    Mozart's variations on Twinkle (Inequality), In the Hall of the Mountain King (Advanced Multiplication), Bach's prelude in C minor (Algorithm), The Blue Danube (Divisibility),
    Satie's first Gymnopedie (Temple of Primes).
  - Levels have one battle theme, Mozart's G minor symphony with quiet stretches for thinking; bosses have Beethoven's Fifth; the results the Ode to Joy; Claude's visit the Sugar Plum Fairy.
  - Into a level: the screen goes black in a circle, like a clock's hand (two hands after a flash for a boss), while a climbing motif leads over to the level's music.
  - Footsteps are much quieter, and rarer while running.
  - START or A during the title's film leads to the finished title first; only the next press goes on to the files.
  - A proof that any text of a level gives away is the official one and sets par, if everything it uses is there by then. This changed nine levels.
  - Style only asks for what a level's introduction tells the player to do, not for what only its hints say (example: `apply` in the last level of Advanced Addition World).
- **2026-12-27 19:34-19:38** — Build 70: a new file picker, people who turn to the hero, `exact?` and `apply?` that ask.
  - The file picker matches the title screen: drifting clouds, small capitals, three files as cards; the chosen one is framed and the hero walks in it.
  - Gregor and Herr K.: the hero walks right up to them, and they turn to him while they talk. Only A makes anyone talk, never an arrow key. When Advanced Multiplication World opens,
    Gregor steps aside to his place beside the road, where the hero stops right in front of him. His lines are one sentence each. The road stub with Herr K. is longer.
  - `apply?` lists what it finds with the goal after it, and the player chooses; `exact?` proposes, A accepts, B refuses. The steps show the `apply` or `exact` that was run.
  - In a list of theorems left and right are for quick ways: the first or last one in sight, then the end of the list, then "More...". SELECT turns the direction of a rewrite instead,
    SELECT held opens the help page.
  - Code in help texts and descriptions is highlighted as in the proofs, if the setting is on.
  - The simp packs have a page that lists their theorems (SELECT in the shop).
  - The island's music is slower and calmer; the whole house has one piece of music.
  - Only looked into, not built: a tactic that removes hypotheses, and `repeat rw` as something to buy.
- **2026-12-27 20:32** — Build 71: help for the marked tactic, numbers from 10 on, names of new facts.
  - In the list of tactics SELECT opens the help page of the marked one.
  - The builder of numbers has an entry "10+": a dial for 10 to 120, up and down by one, left and right by ten.
  - The steps show the name that `have` gives to a new fact: `have h2 : ...`.
  - `simp` on the goal says "no progress at goal", as perhaps a hypothesis was meant.
  - Only discussed: `obtain all`, `push_neg`, `simp_all`, the symbol ¬, `specialize`.
- **2026-12-27 20:52** — Build 72: new tactics, and ¬ in the proofs.
  - `specialize` is taught in the first level of the Temple of Primes, which explains it and uses it.
  - The shop has three new tactics: `clear` (10 coins, after Implication World; it does not count as a step), `repeat rw` (20 coins, a shortcut, to the left of `rw`) and `simp_all`
    (150 coins, automation: no style marks). `simp_all` was compared with real Lean on random goals.
  - `push_neg` is gone from the shop; who had it gets the 50 coins back. `obtain` takes one hypothesis, as in Lean; "all" is gone.
  - `P → False` is shown as `¬P`.
  - Files of earlier builds are converted.
- **2026-12-28 02:31** — Build 73: a hunt for bugs and glitches, with random buttons in all levels and rooms.
  - `apply?` could offer the wrong theorems after a proposal that proves the goal, if another goal follows. A proposal that proves the last goal shows "No goals".
  - `by_cases h2 : ...` in the steps, as the fact is called; the titles of `have` and `by_cases` name it, too.
  - With the small font the inverse titles (as "tactic:") had broken letters after a page with a portrait.
  - With the small font the lines below the maps had the normal font until a text had been opened.
- **2026-12-28 04:27-06:14** — Build 74: higher limits, new style rules, folders in the sandbox. (The user split the plan into three builds, one after the other: this one, then the
  sandbox's tactics, axioms and levels, then larger numbers.)
  - Style: ring, simp_all and norm_num cost nothing from Divisibility World on. norm_num still costs all style marks in the five levels that it does alone; their introductions say
    "Try without `norm_num`", its help page does not. simp, simp_add, decide, tauto and trivial are free from Algorithm World on, as before.
  - A proof with claude gets a quarter of the points, except in Fermat's Last Theorem.
  - The results name the tactic that cost the style marks ("Try without ring"), claude always.
  - Ten hypotheses ("max. 10 hypotheses"), five goals, 64 steps of undo, without a message when there is nothing older. The screen shows as many as before and scrolls. Proofs may be longer; the
    counter stops at 255. The cartridge RAM of the sandbox may be used for this, except where the user's files are.
  - The steps show `have h2 : P := by` and indent what proves P; only for `have`.
  - Texts and hints say `cases h`, `induction n` and so on without `with ...`, as the game has no such thing.
  - A level begins with its title and context dropping in from the top while the bar comes from the bottom.
  - The sandbox has folders of the user's own (one level deep), and room for 20 files.
  - Found on the way: proofs with tactics no longer worked in the sandbox ("unknown command"), also in build 73, as its stack overwrote data of the screen. All examples are tested now.
- **2026-12-28 05:45-06:14** — Build 75: the sandbox can prove the game's levels.
  - It has the tactics that the reference proofs use, with the names after `with` as in Lean. No claude, xyzzy, ring, norm_num, simp_all, exact?, apply?, rwa or obtain there.
  - Exactly Lean's three axioms (propext, Quot.sound, Classical.choice); the excluded middle is proved from them. `#print axioms name` lists what a theorem rests on.
  - A folder "Levels" with a file for each world: every level as a theorem with its reference proof, Fermat's Last Theorem as `sorry`. Later worlds import earlier ones. The files open like the
    examples; saving makes a copy of one's own.
  - The editor's menu can check only the theorem at the cursor.
  - Found on the way: `axiom` never worked in the sandbox on the Game Boy.
- **2026-12-28 07:29** — The user wants other music for the Temple of Primes, mysterious and a bit dramatic. Proposals were made; nothing is chosen yet.
- **2026-12-28 07:45** — Build 76: numbers up to 999 in the levels (the last of the three builds of 06:14).
  - "10+" in the builder of numbers opens three digits: left and right choose one, up and down change it. The dial from 10 to 120 is gone.
  - Tactics compute with numbers up to 999 (norm_num made none above 127), exactly up to 60000 on the way.
  - Found on the way: decide and trivial took two results above 60000 for equal, so 300 * 300 = 400 * 400 could be proved. Such results count as unknown now.
  - Found on the way: A and SELECT pressed at the same moment in the builder could crash the game, also in earlier builds.
- **2026-12-28 07:56** — The user wants to hear the six proposals for the Temple of Primes as the Game Boy would play them, before any of them goes into a build.
- **2026-12-28 08:40** — Build 77: the Temple of Primes has the music of the title screen, in place of Satie's Gymnopédie; none of the six proposals.
- **2026-12-28 09:32-09:35** — Build 78: the code on the title screen is every level of the game with its proof, from the first of Tutorial World to Euclid's theorem.
  - One seamless scroll, without imports or any other sign of where a file ends; after three minutes it begins again.
  - Laid out for 20 characters; names of more than 15 letters are shortened (`succ` is S, `zero` is 0). Real Lean accepts the text; Fermat's Last Theorem is `sorry`.
- **2026-12-28 13:22** — Build 79: the scroll on the title screen begins with `zero_add`; the levels of Tutorial World come at the end of the round, after Euclid's theorem.
- **2026-12-28 14:43** — Build 80: the observatory (≤ World) has the first movement of the Moonlight Sonata, bars 1 to 28, in place of the variations on Twinkle, Twinkle. The user also asked for a list of all songs.
- **2026-12-28 14:46** — A crash while a level of Addition World was loading: found and fixed in build 80, with everything similar.
  - The entry animation (since build 74) wrote the address of its raster table in two halves; the screen refresh between them read a wrong table and switched the display off for good. The same could happen when the animation was set up.
  - Similar places are protected now, too: title, file screen, the text's own raster table; and the bar of the results, which could run on into other memory when it was stopped at the wrong moment.
  - `gb_race.py` sends interrupts to these places and to random ones. The build now fails when bank 0 is too full.
- **2026-12-28 16:16** — New music for Addition World and Advanced Addition World, by Bach; the user got samples of three pieces for each.
- **2026-12-28 16:24** — Build 81: Addition World has the Air on the G string, Advanced Addition World the Toccata in D minor in a steady arrangement.
  - The Toccata: strict time, no silences; the three calls over running notes, the cascade, then the beginning of the fugue, which leads back to the opening.
  - Music takes a third less room: a length is only stored where it changes.
- **2026-12-28 16:28-16:35** — The user heard the shop's music again and wants proposals for another one: smooth, and like a shop.
- **2026-12-28 16:40-16:48** — More proposals for the shop's music: a Turkish bazaar with shady dealings, mischievous pieces, and The Entertainer in several arrangements (smooth, capricious, slower).
- **2026-12-28 16:52** — Build 82: the shop has Tárrega's Capricho árabe in place of the Habanera.
- **2026-12-28 18:14** — The user asked for the texts of build 82 as files again.
- **2026-12-28 18:23-18:25** — Build 83: `intros` in the shop, and `assumption` finds hypotheses with quantifiers.
  - `intros` (10 coins, after Implication World) introduces everything in front of the goal in one step, all of it or nothing. As in Lean it does not open `≠` and `¬`; the sandbox's `intros` did, and is now like Lean, too.
  - `assumption` and `contradiction` compared statements with quantifiers in cartridge RAM without switching it on, so in "Prime or composite" the hypothesis was not found. The fuzz test of the engine now fills that memory with garbage before each step.
  - Save format NGBF, because the simp packs and the library's marks move by one; NGBE is converted.
  - Bank 0: two tables of the tactics are formulas now.
- **2026-12-28 19:09-19:21** — Build 84: drafts of unfinished proofs.
  - In a level's menu "Save and leave" takes the place of "Back to map" once a step is made; whoever comes back goes on where they were, undo included. Only leaving saves, not every step.
  - Each save file has its own drafts, one per level; they share 8 KB, and the oldest goes when it is full. The sandbox gives a ninth of its memory for it (its largest file needs less than half).
  - A level with a draft has three dots on the map, and its line says "draft" and "A:resume". Finishing the proof, or restarting and leaving, removes the draft.
  - The screen that asks which statement to copy from says "Copy from statement" instead of "From where?"; the next screen stays as it is.
  - "Products" in the Temple of Primes has 3 stars instead of 4.
  - The list of steps said "apply?" instead of what was found: the compiler lost an address there.
- **2026-12-29 02:26** — Build 85: a hunt for bugs and glitches.
  - Two buttons in the same frame count one after the other, everywhere (`getkey`). LEFT and A at once in the library opened a page that does not exist.
  - An emulator that reports what a real Game Boy would do wrong without a word (`fuzz/strict`): cartridge RAM while it is off, writes to ROM, video memory at the wrong moment, unwritten stack.
    Nothing was found but harmless reads of the stack.
  - The proof engine on the Game Boy and on this machine did the same in 1.7 million random steps (`fuzz/engine/compare.py`).
  - Random buttons outside the levels and in the sandbox, too (`gb_roam.py`), and two at once.
- **2026-12-29 02:32-03:55** — The user asked for a final scene with credits, a new pet, music in the last level, and a comparison of the sandbox with Lean; see the next builds.
- **2026-12-29 03:55** — Build 86: the sandbox compared with the real Lean, command by command (`fuzz/lean`).
  - 628 unusual files and 1400 that were changed at random. No false statement was ever proved, and what Lean refuses is refused.
  - One thing had been accepted wrongly: `theorem t : 3 = 4 := Eq.refl 3` was read as `3 = 3`.
  - Endless loops ended: `unfold` of a definition at a hypothesis, `cases` on some equations.
  - `rw [f]` with an own definition f did nothing on the Game Boy.
  - A file that ends with `(h : T)` was "unexpected end of input".
  - Printed names: `fun (f : Nat → Nat) => f x` showed `_ x`.
  - As in Lean now: `rw` closes a goal that is the same without unfolding, `rewrite` does not; the order in which `rw` looks for its pattern; `case` with the names of premises and `?a`; too many names,
    alternatives that appear twice or are never reached, and `a < b < c` are errors; `trivial`, `Iff.rfl`, `>`, `true` and `false` exist.
- **2026-12-29 04:16** — The user will have pictures of the people made elsewhere and asked for the format: a kit with instructions was sent, nothing in the game changed.
- **2026-12-29 02:32** — Build 87: the last scene.
  - Back on the island after Fermat's Last Theorem, Claude is there with his music, thanks the hero and leaves; then the credits.
  - The credits are the text of "About", rolling up a night sky; the hero, the dog and Claude walk past everybody they have met. "Proved by" and the player's name, then the title of the game with fireworks.
    A: faster, START: on to the title. Afterwards the title screen. Music: Dvorak, the Largo from the New World.
  - From the next time on Claude is a pet in the house, with a basket on the other side of the hall from the dog's.
  - His music plays in the level of Fermat's Last Theorem, too; the way in has a run up the scale of its own that leads into it.
- **2026-12-29 09:11** — Build 88: new credits.
  - Half as fast, in Computer Modern (roman, headings bold), drawn letter by letter while the sky rolls. Without the parts of "About" that tell beginners what to do.
  - Music: Handel, See, the conquering hero comes, with drums; the passage in the middle is arranged freely.
  - New pictures for Claude were a company's logo and are not used; his figure stays.
- **2026-12-29 09:17-09:24** — Build 88, too: the game's own engine compared with the real Lean (`fuzz/engine/against_lean.py`); what differs on purpose may stay, bugs may not.
  - 25,000 random steps, half of them aimed at `exact`, `apply`, `apply ... at`, `rw`, `nth_rewrite`, `have` and `specialize` with instances of the theorems of the library. What both accept has the same result, and the
    engine accepts nothing that Lean refuses.
  - One bug: `apply h` was refused when the goal is word for word what h says and begins with a "for all"; `exact h` worked.
  - Differs on purpose: numbers that nothing fixes have to be given, statements have at most 48 signs, `symm` is only for equations, `specialize` wants all its proofs.
- **2026-12-29 11:29** — Build 89: the screen that asks which statement to copy from has "Copy from stmt" at the top, for statements and for numbers; the line at the bottom that said the same is gone. The next screen stays.
- **2026-12-29 19:36** — Build 90: another music for Claude, mysterious but lively, without long notes. Of three proposals (Bach's Badinerie, Paganini's Caprice 24, Mozart's Turkish March) the user took the first.
  - It plays wherever Claude is: his visits, the last scene, the level of Fermat's Last Theorem. The way into that level climbs in B minor and ends with the upbeat of the piece.
- **2026-12-30 02:58** — Build 91: longer credits.
  - All contributors of the original's repository, with their full names where they are known. The additional levels say which: Power World; drafts of Even/Odd World; drafts of Divisibility, Prime and Hard World (drafts in the original's repository, not the worlds of this game).
  - A part "GB edition": programming, visuals, sound, the composers, who directed, what made it feasible, the licence.
  - The original's licence, Apache 2.0, is ours, too: `LICENSE`, and the usual notice in the credits.
  - The hero, the dog and Claude cover the people they walk past.
- **2026-12-30 03:25** — Build 92: Gregor on the way up.
  - On the first way from Advanced Multiplication World to Divisibility World he runs after the hero, catches up halfway, hints that what lies ahead is harder and that nobody remembers writing it, and goes back to his place. Once; not when Divisibility World is complete already.
- **2026-12-30 10:43** — Build 93: the credits keep time.
  - Hero, dog and Claude take a step every four pixels of the way, tied to the ground under them.
  - Text, way and people move together, in every fourth picture: the way by one pixel, the text by half of one. A line of text is about 15 seconds in sight. A held: all of it twice as fast. If a line is not ready, all of it waits.
- **2026-12-30 11:08** — Build 93, too: the people in the credits stand on the ground, a little behind the three. Three speeds to choose from (`BEAT` in `gb/finale.c`: 6, 4 or 3 pictures); 4 until that is decided.
- **2026-12-30 11:12-11:40** — Build 94: the sandbox, Claude at home, more sayings.
  - Sandbox: left and right in its lists go to the first or last line in sight, then to the end, as in the game's lists. Lists are drawn only when something changes, so a held button
    repeats in time; the editor draws from near the picture on, not from the file's beginning (up to four times as fast).
  - Sandbox crash with a slow map afterwards: could not be reproduced. One way to crash was found and closed: a failure outside of a check (no room for a name or a token) jumped nowhere;
    now it ends in the file list.
  - Claude's basket is a little data centre without a caption. One talks to him instead of petting him, and he says what he is doing: one word by chance.
  - Credits: 5 pictures for each line of the sky (a little faster than the fast one of the three); less space in the GB edition.
  - Everyone begins with 0 coins.
  - The first time in the Tutorial: a short greeting, then the world's explanation by itself (later that day: in every world).
  - Herr K. and Gregor have 35 sayings each, adapted from literature in our own words. Every talk begins with one by chance, then comes what matters (the price, what is missing).
  - repeat inside repeat: "it repeats already". Highlighting: repeat and what it repeats are both black.
  - Par of Tutorial level 8: 7.
- **2026-12-30 11:52-12:01** — Build 94, too: par, greetings, info.
  - Par counts what is easy to save in the reference proof: the same step several times becomes one `repeat`, and what is not needed is left out (`par.py`). 18 levels are lower, among
    them Tutorial 8 (7), Addition 2 and 4 (6 each). Costs in the shop stay as they are.
  - The first time in any world its person greets the hero, then the world's explanation follows by itself. Talking later: hints only.
  - SELECT on a level's circle: about the world, then with A about the level.
  - The dog's basket has a bone instead of his name. When he first appears he says three things, the last one is his theorem.
- **2026-12-30 12:52** — Build 95: `repeat rw` is for sale from the start (before: after Implication World) and is the first in the shop's list.
- **2026-12-30 12:53** — Build 95, too: the reference proofs meet par.
  - `replay.run_level` gives the proof that par counts: in the tests, in the sandbox's folder Levels and in the three texts after a victory that show a longer one (Tutorial 8, Multiplication 7, Implication 11).
  - Par comes from `repeat` alone. Implication 4, 5 and 9 have par 4 again: 3 would leave out a step that the level's own hints ask for.
- **2026-12-30 12:55-13:04** — Build 95, too: the beginning of a new game.
  - Clouds everywhere; they draw back from the hero's house, then he comes out of its door. Only in a file in which nobody has been met yet.
  - The sayings of Herr K. and Gregor are one screen each (`gen_npcs.py` refuses longer ones). What matters then (the price, what is missing) stays a screen of its own.
- **2026-12-30 13:08-13:20** — Build 95, too: cheats, prices, the first visit.
  - The cheat file: DOWN on a world's circle on the island wins all of that world with its coins (not Fermat's Last Theorem, which would start the credits; at Addition World, where DOWN is a road, only as long as it is not
    complete). Inside a world UP or DOWN on a level's circle wins that level.
  - The first time in a world: no greeting any more. The hero walks up to the person, and the explanation slides up from below.
  - Doubled prices: exfalso, repeat rw, contradiction, rwa 40, assumption, clear, intros 20, obtain 80. Not doubled: automation (norm_num, ring, simp_all, claude), the searches exact? and apply? (the shop would cost more
    than there is to earn without steps under par) and the simp packs.
  - Hints: the first one bought in a level is 5 coins, the second 10, the third 15 and so on.
  - The people on the map stay in sight while a place is uncovered: the clouds' steps leave their tiles alone.
- **2026-12-30 16:22** — Build 96: credits and Claude's words.
  - DOWN held: the credits run about four times as fast, all of it together (letters are drawn by an assembly loop now). A stays the little faster one.
  - Claude says one screen each time he comes out, and no longer where he can be found afterwards.
- **2026-12-30 18:11** — Build 97: the credits as the user has edited them: thanks for playing first, a heading for the original game's part, only Power World among the additional levels, no list of contributors. About 2:40 long.
- **2026-12-30 18:38** — Build 98: 72 texts as the user has edited them (`texts.py import`): nearly everything that the people say, Alfons's remarks, and the game's introduction.
- **2026-12-30 18:52** — Build 99: cheat mode instead of the two files that were made in advance.
  - No "Cheat" and "Dev" files any more, and no A B A B. Files that are there already are left alone.
  - On the circle before the house DOWN, DOWN, LEFT, LEFT: cheat mode, for this file and for good. On a circle, an arrow that does not move the hero then wins the level, or all of the world, with 100%. In Power World the first
    time wins all but Fermat's Last Theorem, the next time that, too, and the credits follow.
  - A dot in the lower right corner of the screen shows it, on every screen but the credits; what stood in the corner moves one place to the left.
  - Asked for beside the build: three new drawings of Alfons to choose from.
- **2026-12-31 02:26** — Build 100: a new Alfons, and the library's files in one piece.
  - Alfons looks like the third proposal: ************************************************************.
  - "Congrats" wherever a text said "Congratulations". The model is called GPT-6.3 Astra in the introduction, too, as in the credits.
  - Prelude, MyNat and Arith are one file each in the sandbox's editor; what comes next is loaded while one scrolls, without a jump.
  - The shades were inverted in a world after "About" in the menu: repaired.
  - In "About", ordinary words were grey as if they were code: repaired.
  - What a person says when the world is complete comes once, for each file; then the three usual lines again.
  - Asked for beside the build: proposals for more useful lines of the people.
- **2026-12-31 05:49** — Build 101: two more levels in the Temple of Primes, hints that are not given away, people who look where they walk.
  - The Temple begins with "One is not prime" (`not_prime_one`, not with norm_num), which the level "Two primes" then uses. Before Euclid's theorem there is a level for `2 ≤ n ! + 1` (`two_le_fact_add_one`), which says that it
    prepares for the final boss. Euclid's theorem uses it: par 17. 103 levels, save format NGBG; older files are converted, and the new levels are open in them.
  - Euclid's theorem: the help has "Proof:" without names of theorems, and nothing of the first step. The first hint is to use `exists_prime_factor` on the right number, the second one says how.
  - The same in other levels, where the introduction said what the first hint says: Divisibility World 4, 5, 10, 12 and in the Temple 57, "Two is prime", "Prime or composite" and "Strong induction". The original levels have no such place.
  - In the preview of a theorem its variables never have the name of a variable behind ∃ or ∀.
  - The library's definitions have `pred n` and `is_zero n`. The text about `claude` ends with the price.
  - Credits: "Directed by" is not bold, "Made with" instead of "Made feasible by".
  - Gregor steps straight up out of the way, is seen from behind meanwhile and turns around at the end; when he runs after the hero he looks where he goes, too.
- **2026-12-31 06:05** — (Build 101) All people who walk look where they walk: Herr K. on his way to the shop and through its door, and Claude when he leaves.
- **2026-12-31 06:12** — (Build 101) SELECT explains the sandbox: on its circle on the island and in its list of files, where START now has what SELECT had (move, rename, delete).
  - Herr K. says it, briefly: a subset of Lean 4 and what is in it, what is missing, that a Lean 4 kernel on the Game Boy checks everything, and why the levels have a Lean of their own (menus, speed, no kernel).
  - Asked for beside the build: helpful lines for Gregor and for Herr K. (his about simpler things), to alternate with their usual ones: proposals first.
- **2026-12-31 06:47** — (Build 101) Level 2 of Addition World, `succ_add`, has two stars.
- **2026-12-31 07:02** — (Build 101) Every second time Herr K. (while he blocks the way) and Gregor say something useful about the game instead of a saying, one line after the other: `HELP_K` and `HELP_G` in `npcs.py`. These may take two screens.
- **2026-12-31 07:03** — (Build 101) A file that can only be looked at shows no buttons for editing: "B:back START:menu", and nothing of the kind in its menu. For a long file of the library the menu has only "Close".
- **2026-12-31 07:48** — Build 102: SELECT on a world's circle gives the explanation. It does so for all eleven worlds and the sandbox; Herr K. says so plainly now.
- **2026-12-31 07:51** — Build 103: SELECT does nothing on a world's circle on the island any more (this corrects Build 102). The explanation is inside the world, at its person. Herr K.'s line about it is gone. On the sandbox's circle SELECT still explains the sandbox.
- **2026-12-31 07:52** — Build 103: once he is paid, Herr K. waits until the clouds have parted, then walks along the road and into the sandbox (not into the shop).
- **2026-12-31 07:55** — Build 103: the sandbox's example files are only Features and LittleFermat. Features shows every feature and tactic once, with an example as short as can be and no redundancy; Examples, MyNatDemo, Tactics and Recursion are gone.
  - Build 104: some ten tactics were still missing in Features (exists, intros, show, change, revert, case, try, first, trivial, rewrite); now each has its place, and the file is no longer than before.
- **2026-12-31 15:09** — Minigames, test ROM 1 (`minigames/`, apart from the game): all eight ideas from the brainstorm are playable, each with one of the people as host: Rewrite Rush, Tauto or not?, Prime Sieve, Euclid's Tiles, Nim with Gregor, Successor Stack, Fetch!, Domino Induction. A menu, rules, best scores, pause. No coins yet.
- **2026-12-31 16:56** — Minigames: a web page of their own to play them in the browser (`minigames/build_web.py` puts the ROM and its texts into the main game's page); best scores are kept in the browser, apart from the main game's saves.
- **2027-01-01 04:30-05:33** — Build 105: made ready for a public release.
  - Title "Natural Number Game – GB edition". A short `README.md` with five pictures, `THIRD_PARTY.md`, and a line in the level files that come from the original. Apache 2.0 wants the changes named: README and web page do.
  - Web version in `docs/index.html` (`web/build_web.py`), for GitHub Pages: short text, its fonts built in, nothing loaded from elsewhere, no words on the console but the buttons', "Export save" and "Import save", no save made in advance.
  - No absolute paths: `paths.py`; GBDK-2020 is taken from the PATH.
  - The log of prompts stays out of the repository (`raw.md`, ignored). This file stays in it. Some passages in the history are blacked out.
  - The minigames are shelved and kept outside of the repository.
  - Repaired: when a level began, the font on black could flash for one picture, in most worlds. The music's first notes took so long that the first lines of the picture were missed; the picture comes first now (`gb_enter.py`).
  - Beside the build: a trailer of 20 seconds, made of the game's own pictures and music.
- **2027-01-01 06:44** — README: the pictures are title, island, Herr K., the Count, Euclid's theorem almost proved, a result with style marks, and the sandbox. Links to roos-j's GitHub pages. The minigames stay in the history.
  - Found on the way: the tests' reading of `rw ... at h` mixed up two names in Euclid's theorem (the game is right), and the last two levels were not in the ranges of the long tests. Both repaired; they pass.
- **2027-01-01 06:51** — README: the screenshots stand together, without words between them.
- **2027-01-01 06:55-07:45** — Build 106: the coin economy, tight but not impossible.
  - Hints in the Tutorial are free (the offer is a question with yes and no). Elsewhere the first in a level costs 5 coins, every further one 10 (asked at 07:42).
  - In the shop: `exact?` after Implication World, `apply?` after Power and Implication World (150 coins), `ring` after Power and Algorithm World, `obtain` 50 coins, simp pack 2 50 coins. The list has the new order.
  - Nobody is shut out from the end: who has every level but Fermat's Last Theorem at 100% and fewer than 666 coins gets `claude` from Alfons at a discount, for all that is left, or for nothing if nothing is left. He says so.
  - Considered and left: cheaper hints, coins for practice, a dearer sandbox, more for steps under par.
  - The result screen: when the count was done, the number of steps was 0 for two frames. Found in the footage for the trailer.
  - Beside the build: the trailer has 30 seconds again. Then (07:40): the title music throughout, `mul_assoc` in place of `add_comm`, the flight goes up to Implication World and the clouds part place by place as in the game, a sharp title at the end.
  - Web page (07:45): the save can be exported on claude.ai, too, where the button was hidden (as a zip archive, other files are not allowed there; Import save takes both). The keys can be changed in the table of controls; the browser remembers them.
- **2027-01-01 07:57-07:59** — Build 107: every level has a style line on the result screen. A level that asks for nothing in particular has one mark, for a proof without automation (it was counted like that before, but nothing showed it). Scores and coins stay what they were.
  - Beside the build: the trailer ends in the lettering of the game's own title, the scenes glide into each other, and the result screen in it shows the style. Asked for: other lines of the people, to choose from.
- **2027-01-01 08:40-08:41** — No new build, the ROM is the same byte for byte.
  - The README is the user's own text now.
  - The repository is in order: nothing but texts at the top, every Python file in a folder by what it does (`game/`, `generate/`, `tests/`, `tools/`, `art/`, `levels/`), what the generators write for the Game Boy in `gb/generated/`. `AGENTS.md` has the table. Files that nothing used any more are gone.
  - `.gitignore` has the usual things: build results, caches, archives, the bundle.
  - Beside it: in the trailer the Count says "Modus ponens...", Herr K. "It is possible. But not now.", Gregor "One morning I woke up...".
- **2027-01-01 09:14-09:15** — The trailer comes into the repository as scripts (`trailer/`), the mp4 does not, nor is it part of a release: a GitHub workflow films it and puts it on the website. The README links to it there.
- **2027-01-01 09:38** — The folder `texts/` goes, as the game is not built from its text files. (`edits.json`, which the game does need, is now in `generate/`; `tools/texts.py` can still write the files, outside of git.)
- **2027-01-01 09:38-09:49** — Fewer folders at the top:
  - The source of the game is in `src/`: `gb/` with the generators in it, `reference/` (the Python twins: `engine/`, which was `game/`, and `sandbox/`), `levels/`, `art/`. `fuzz/` is in `tests/`.
  - `web/` and `trailer/` stay at the top. `paths.py` is a file at the top, `tools/` and `texts.py` are gone.
  - Commit it according to the conventions.
- **2027-01-01 13:32** — A trivial change, to try out pushing to GitHub from here (this entry).
- **2027-01-01 13:50** — The trailer has a page of its own on the website (`trailer.html`: a player, a button to the game), and the README links to it.
  - README in this order: title, one sentence, links, screenshots (with a proper heading), then the description as "Features". The section on the controls is gone.
  - A section "Use of AI": the models the project was made with, and that `instructions.md` has detailed notes on most of the development, though some work was done without being recorded there.
- **2027-01-01 14:03** — The trailer starts by itself on its page. In it "New worlds to explore" takes the place of "The original worlds and more".
  - README: a badge with the state of the build under the title, the links in one line, the screenshots next to each other without a heading, as many in a row as fit.
- **2027-01-01 14:09** — Build 108.
  - Cheat mode begins only in the second file, with DOWN DOWN LEFT LEFT DOWN LEFT DOWN LEFT before the house. A sound plays, and sparkles fly out from the hero. Files that have it already keep it.
  - The sign on the roof of Divisibility World says "a|b" instead of "3|12".
- **2027-01-01 14:50** — Make the project easy to build on Windows, with more helpful instructions for building it; commit only this work.
  - `src/gb/build.py` is the whole build, the same on Windows, Linux and macOS, with Python and GBDK-2020 only, which it can download; `build.sh` and `release.sh` call it.
  - `.gitattributes` keeps LF line endings everywhere. A workflow builds the ROM on Windows and Linux and checks that it is the same.
  - The README says briefly how to build; `BUILDING.md` has the options, help with problems, and what everything else needs.
- **2027-01-01 14:53** — Update the look and movement of the Claude-like character.
- **2027-01-01 15:04** — Correct the build 109 attribution and make the commit prefix and co-author match the working agent in both instruction files and the standing rules above.
- **2027-01-01 15:27** — Build 110.
  - A new save format that is made to last, so that new worlds, levels, theorems and tactics can come without breaking a file. No second copies. The files take half of one bank of the cartridge RAM from undo and the sandbox, the other half stays the sandbox's. Only what is needed is held in the work RAM.
    A wrong check sum repairs a file. Files of builds 101 to 109 are taken over, older ones are named as too old. Before it the sandbox's examples were tested with the lower limit of terms.
  - On the web page Z is A and X is B now (it was the other way round). Keys that somebody has chosen stay.
  - In lists, menus and texts START does the same as A, except where it has a function of its own. The button hints on the screen stay as they are.
  - A pressed during an animation, such as the one at the start of a new game, makes the rest of it go by at once.
- **2027-01-01 16:15** — Build 111 (planned from 15:41 on, started once build 110 was there).
  - New writing in the worlds: 1|n, n|0 and n|n! on the boards of Divisibility World, 2+2=4 and a+0=a in the middle of the blackboards of Tutorial World, 0^0=1 on every second scroll of Power World, the primes 2 3 5, 7 11 13, 17 19 on the altars of the Temple (n!+1 does not fit there).
  - The hero stays where he is when he buys the sandbox. When he stops beside Gregor he looks at him.
  - Left and right move fast in the shop's list. The help page of `claude` ends without the line about its price.
  - The panel slides away after a talk with Gregor as smoothly as with the others (the cause was to be found first).
  - Level 8 of the Temple is called "n!+1". "Prime or composite" has 4 stars.
  - The README's pictures of Herr K., the Count and the result are the ones from the trailer, as regular screenshots.
  - Three proposals of a cover, shown on a grey cartridge, in the style of the labels of the time. Chosen: the Temple of Primes at sunset, the title in Computer Modern (ivory, no gold), N in blackboard bold in the sun, "GB edition" like the title and nothing else below. As a realistic cartridge (a 3D model), straight from the front and without a margin, it is the first picture of the README, as high as the others; the title screen is the second, and the picture of the island goes.
  - Afterwards: a hunt for bugs and glitches in the pictures, and a build with what it finds.
- **2027-01-01 16:55** — The cartridge in the README gets a white margin, so that it takes the same space as the screenshots and the grid is even.
- **2027-01-01 16:57** — The README's picture of a proof shows a moment with rich mathematics in which nothing is false (strong induction: every number has a prime factor); a real picture of the game.
- **2027-01-01 17:02** — Build 112, with what the hunt for bugs finds.
  - A new game begins with a clean slate: erasing a file really clears it, and above all its settings. So every file has its own settings, and a new game the default ones.
  - Par of 2+2=4, the boss of Tutorial World, is 6.
  - Three level introductions say which buttons the new thing needs: START for inputs (Precision rewriting), left and right in the list of tactics (2+2=4), SELECT to copy (`have`). The others stay as they are.
- **2027-01-01 17:31** — Build 113: after the screen of a new world "NEW WORLD" was still to be seen in the bottom lines for a moment. Nothing of a panel stays there any more, after talks neither.
- **2027-01-01 17:55** — The trailer's page plays with sound: at once where the browser allows it, else from the first click, touch or key on.
- **2027-01-01 17:57** — The browser version has its sound on from the beginning, and below the console only the controls and their keys.
- **2027-01-01 18:05** — The README's link to the ROM leads to the file on the website (`nng-gb.gb`), which the workflow puts there with every push.
- **2027-01-01 19:19** — Build 114. Trace and fix the damaged portrait in Claude's second conversation. Give Little Fermat and Claude the usual portrait panels in the house. Commit and push the release, then put the computer in standby.
