# nng-gb

nng-gb: Lean's Natural Number Game (NNG4) as a Game Boy ROM, plus two new worlds
(Divisibility, Temple of Primes), a tactic shop, and a small Lean 4 sandbox that runs on the Game Boy.

## Standing rules from the user

1. **One commit per prompt.** Every prompt that changes project files gets exactly one commit, made when the
   work for that prompt is done. Prompts that change no files (brainstorms, questions, explanations) get no commit.
2. **Keep the prompt record.** Append each prompt that changes project files to `raw.md` (time in US Eastern, the prompt
   text). That file stays local: it is in `.gitignore` and never goes into the repository.
3. **Record instructions.** Every instruction the user gives, past and future, goes into `instructions.md`,
   in your own words, with its date and time in US Eastern time. Add new ones in the same commit as the prompt.
4. **Commit conventions** (every commit):
   - Author: the user. Take the name and email from the previous commits' author
     (`git log -1 --format='%an <%ae>'`); never write them into files.
   - Use the agent that did the work (Claude or Codex) for both the prefix and the co-author trailer.
   - Write a single line `[agent] TEXT`, at most 150 columns in total, followed only by trailers.
     Replace `[agent]` with `[claude]` or `[codex]`. Name the actual model in the trailer.
   - Claude example: `[claude] Add X` with `Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>`.
   - Codex example: `[codex] Add X` with `Co-Authored-By: Codex (GPT-6) <noreply@openai.com>`.
5. Refer to the user only as "user" in files: no name or other personal details anywhere in the repository
   (the commit author field is the only exception).
6. Keep this file and `CLAUDE.md` identical in content; when a general instruction is added, update both.

## Builds

- Every ROM handed to the user is a numbered build: run `python3 src/gb/build.py --release`. It raises the number in `src/gb/BUILD`, builds,
  and writes `nng-gb-build-N.gb` at the top of the repo; the title screen shows "build N". Plain `src/gb/build.py` (for
  testing) keeps the current number. Commit `src/gb/BUILD` with the prompt's commit.
- `build.py` is the whole build and needs only Python and GBDK-2020 4.3.0 (`GBDK_HOME`, `ext/gbdk`, where `--get-gbdk` puts it, or the PATH); `build.sh` and `release.sh` only call it. It must work on Windows,
  too: `.github/workflows/build.yml` builds on both systems and compares the ROMs. `BUILDING.md` is the explanation for others: keep it up to date.

## Layout

| Folder | What is in it |
|---|---|
| `src/gb/` | the Game Boy program (C, GBDK-2020): `build.py` (`build.sh`, `release.sh` call it); `sb/` the Lean sandbox; `generated/` what the generators write, never edited by hand |
| `src/gb/generate/` | what makes `src/gb/generated/`: `gen.py` (levels and texts), `gen_*.py` (`gen_sb*.py` for the sandbox), `gfx_maps.py`, and what they start from: `npcs`, `overrides`, `edits.json`, `music_notes`, the fonts |
| `src/reference/engine/` | the game's engine in Python, the reference for the C code (`eng`, `lean`, `simp`), levels (`nng4full.json`, `replay`), official proofs and pars (`proofs`, `par`), `bosses`, `stars` |
| `src/reference/sandbox/` | the Python reference of the sandbox, its library, files and tests, and `gen_levels.py` |
| `src/levels/` | `mk.py` writes our levels into a checkout of NNG4, `src/` has copies of them, `drafts/` what is not in the game yet |
| `src/art/` | the pictures, as Python code that draws them |
| `tests/` | checks on the emulator: `gb_*.py`, `debug_at.py`, `drive2.py` (the driver); `run_all.sh` runs them all |
| `tests/fuzz/` | random checks of the engine, the tactics and the sandbox |
| `paths.py` | where things are |
| `web/`, `docs/` | the browser version, and the page GitHub shows |
| `trailer/` | the film: `record.py` films the scenes on the emulator, `make.py` puts them together. The mp4 is never in git: `.github/workflows/pages.yml` makes it and puts it on the website with `docs/` and the ROM (`nng-gb.gb`, to which the README links) |

Python files are modules of these folders and run from the top of the repository: `python3 -m tests.gb_house`, `python3 -m src.gb.generate.gen`. Below they are mostly named without their folder.
Nothing but the texts of the project and `paths.py` lies at the top.

- `src/gb/` Game Boy sources (GBDK-2020, MBC5 1 MB). `src/gb/build.py` builds `src/gb/nng4.gb`. `src/gb/sb/` is the Lean sandbox.
- `paths.py` says where the project and its two checkouts are (`ext/nng4`, `ext/binjgb`, not in git; or NNG4 and BINJGB in the environment). No absolute path anywhere. GBDK-2020: see Builds.
- `gen.py` generates `src/gb/data.*`, texts, hints and style tables from the extracted game; `extract2.py` reads the
  NNG4 Lean sources (an NNG4 checkout outside this repo); `src/levels/mk.py` writes our level files into it: Divisibility, Temple of Primes and
  what is new or changed in the original worlds; `src/levels/src/` holds copies of them. `src/levels/drafts/` holds levels that are not in the game yet (Root World). All of them must compile in real Lean 4 with the
  original project. The original's own help texts stay, apart from small additions (`overrides.py`, keys by level number: shift them when levels move).
- `bosses.py`: the bosses are the levels the original calls so, and our own; only they get the music and the platform. `stars.py`: how hard each level is. The
  trophy stands at the end of every world.
- Art: `src/art/` holds everything the maps are drawn from: `px.py` (canvas and the house style, read it before drawing),
  `props.py` (scenery), `buildings.py` (landmarks), `interiors.py` (each world is the inside of its building: theme, walls, furniture; nothing from outdoors; what is written on boards, scrolls and altars is mathematics of that world),
  `scenes.py` (the 11 worlds as finished pictures),
  `island.py` (the world map: the land, and the clouds that cover it at every stage of the game),
  `states.py` (hero, map marks). `gfx_maps.py` cuts the pictures into tiles and writes `src/gb/generated/maps_*.c`, `maptab.c`, `mapgfx.h` and `hero.c`; the ROM loads the tiles line by line while the camera moves (`mg_line`).
  Run `gfx_maps.py` first, then `gen_rooms.py` (the house). `fontart.py` is the hand-drawn font: after a change run
  `gen.py`, then `gen_vwf.py` (the proportional font). Also `gen_digits.py` (the score's digits), `gen_medals.py`, `gen_title.py` (the title screen), `gen_music.py` (sound).
- World map: `gfx_maps.py` makes one map per stage of `island.py` and, for every step between two stages, a script of tile
  loads and cell changes that plays the clouds' retreat (`src/gb/reveal.c`). `sv.revealed` holds what is uncovered; the
  places, roads and stages in `wm_build`/`find_stage` (`src/gb/world.c`) and in `island.py` must agree.
- Rewordings of single level and library texts are in `src/gb/generate/edits.json` (key: `old`, `new`), which `gen.py` applies last and which stops it when the text under an edit has changed.
  After a change of any text check the result: proofs must stay playable, lines on the screen fit.
- Texts: a proof in a text must be playable. `split_rw` (`gen.py`) turns `rw [a, b]` into two steps. A listing of real Lean (`convert.py`) has its lines
  marked (C_CODE) and is always in the small font (`vw_code` in `src/gb/page.c`): `gb_code.py`.
- People: `gen_npcs.py` holds each world's inhabitant (name, voice, what they say) and `src/art/people.py` their pictures and the
  dog's; the talk panel is `src/gb/npc.c`, the dog (Little Fermat) is in `src/gb/rooms.c`. Who they are, their manner and all their lines: `npcs.py`. An entry is
  (name, voice, three hints, special line or None, anecdote or None; Herr K. has sets, of which he says any one line); the anecdote (TALK_DONE) replaces the hints once the world is complete.
  Names are short and not those of real people; personality shows in the manner of speaking, not in jokes or puns, and what they teach stays correct. Nobody ever moves diagonally.
- `src/gb/build.py` compiles only what changed (objects in `src/gb/obj/`, not in git).
- The maps' two bottom lines and the panels are window tiles in the normal font (`hud()` in `src/gb/common.c`, `hud_draw` and
  `win_slide` in `src/gb/npc.c`); a tab in the second line makes the rest flush right. A panel that slides down brings them back itself, from what `hud()` was given last. The tests read the text from RAM (`GB.hud()`).
- Numbers in an expression: 0 is `T_ZERO`, 1 to 95 one byte, larger ones two (`src/gb/engine.h`; `num_toks`, `num_val` in `eng.py`). Always through `num_val` and `num_put`; code that
  walks through the parts by `arity` treats a number as having none. The tactics compute up to `NUM_MAX` (999); what exceeds 60000 on the way counts as unknown, never as equal.
- `prime p` is 2 ≤ p and: every divisor of p is 1 or p. `a < b` is notation for S a ≤ b. `constructor` and `cases` open definitions, `tauto` does
  not. `tauto` must never be stronger than the original's: logic, a = a, and that different numerals differ; no arithmetic, nothing about ≤.
  `decide`: = and ≠ of numbers without variables, with factorials.
- `simp` (`src/gb/simp.c`, twin `simp.py`) is Lean's: a rewriter with the theorems the original marks (add_zero, zero_add), those of the simp packs once
  bought and proved (`PACKS` in `simp.py`; only what Mathlib marks, too), and up to six that the player gives, at the goal or a hypothesis; it may leave a simplified goal. `simp_add` is that with three theorems, as in the
  original. `ALL=1` does the same for `simp_all`. `tests/fuzz/fuzz_simp.py` compares simp.c with simp.py (`c`) and simp.py with real Lean (`lean`): the outcome must be the same in
  ordinary uses, and it must be fast (`gb_simp.py`). `rw` takes one theorem only.
- Fermat's Last Theorem is perfect with `claude`, the only way there is. It counts for the medal and check mark of Power World (`world_done`); nothing
  else may depend on it (`wdone` leaves it out).
- Scores (`src/gb/results.c`): `sv.done` is the best score of a level, 1 to 100, 0 if it is not proved. Steps and style marks count half each (a level that asks for nothing has one mark, for a proof without automation), par / steps is
  never more than 1; 10 coins per star at 100, a bonus for steps under par only with full style. The results screen draws pixels into tiles of its own, and its
  text is in `scr` for the tests (`res_on`). `gb_results.py` checks it for every level; the light and the sparkles are only for under par with full style.
- Prices are in `src/gb/prices.h` and `src/gb/save.h`. Hints are free in the Tutorial. With every level at 100% and too few coins `claude` is sold for what is left (`all_perfect` in `src/gb/shop.c`). The shop and the sandbox must be payable without bonus coins; who wants every hint as well needs some:
  run `check_coins.py` after a change of prices, stars or hints.
- `keeper_say` (`src/gb/npc.c`): Alfons, the shopkeeper, at the bottom of the shop's screen; his face is made of sprites. A
  price passed to `keeper_say`/`person_say` makes A refuse (error sound only) while the coins do not suffice; no text says so. A
  locked tactic shows only its name; asked about it, he hints (KS_TEASE). Every talk begins with the speaker's name.
- Inside a level the person of the world tells the texts (`narrate()` before `show_text_id`), and sells the hints (`src/gb/hints.c`): they speak the text
  as it is, nothing of ours goes in front;
  the button is only there when there is one (`hints_here`).
- Automation costs all style marks (`style_features` in `src/gb/house.c`): simp, simp_add, decide, tauto and trivial in the worlds before Algorithm World (`PRE_ALGO`), ring, simp_all and
  norm_num in those before Divisibility World (`PRE_DIV`), norm_num also in the five levels it does alone (`NO_NORM` in `gen.py`; their introductions say "Try without `norm_num`", its help page
  does not name them), claude everywhere but in Fermat's Last Theorem, and with claude the steps count only a quarter. The results name the tactic (`blame` in the state): `gb_rules.py`.
  What is bought is in `sv.shop`, the simp packs behind the tactics.
- Saves (`src/gb/saves.c`, format NGBH, meant to last): the upper half of bank 9 of the cartridge RAM, 1360 bytes for each file, one copy. The work RAM (`sv`) has only the scores and the marks (`FL_*`, and a bit per world in `revealed`,
  `met`, `told`, `fresh`); coins, best steps and hints of a level are read and written in the cartridge (`lv_get`, `lv_put`, `lv_won`). There is room for 255 levels, 32 worlds, 256 theorems, 64 tactics and 32 items of the shop.
  Every one of them has a permanent number, its place in `src/gb/generate/save_ids.json`: `gen.py` appends what is new (commit it) and stops when something known is missing: renamed (a level's key is world and title): change the entry in its
  place; taken out: put `gone: ` in front of it. Never insert, delete or reorder entries. Within a level new hints go to the end. So levels may move and worlds may come without a new format. More than 15 worlds or 16 items need wider marks in `Save`.
  A wrong check sum repairs a file, never rejects it. What a build does not know in a file stays there. NGBG (builds 101 to 109, bank 0) is converted when it is read and stays until the file is erased; the numbers it needs are in `src/gb/oldsave.h`, which never changes. Older files are
  shown as "Too old", later formats as "Newer file". `gb_migrate.py`, `gb_saves.py`; `tests/saves.py` reads files and `sv` for the tests, most of which begin with an NGBG file in bank 0 (not read any more once bank 9 has the file).
- Music: classical pieces in the public domain only, arranged in `gen_music.py`, which writes `src/gb/generated/music.c` (longer pieces note by note in `music_notes.py`); `src/gb/player.c` plays it, with the effects, once per frame. The user wants it soft and
  beautiful: tones that are struck and fade, no long notes that just stand there, little above C6; levels have a battle theme that leaves room to think, bosses a dramatic one.
  `music(M_*)` lets a song that is playing go on; a jingle interrupts it and it begins again afterwards. Switch the screen off with `lcd_off()`/`lcd_on()`, which keep the music going.
- Into a level: `sweep()` (`src/gb/sweep.c`) blackens the screen like a clock's hand while JG_ENTER climbs; the level's song is asked for meanwhile and follows by itself.
- The official proof of a level is the one in its source, unless a text of the level (introduction, hints, after the victory) shows another one that needs nothing that comes later: then it is that one
  (`proofs.py`, checked by `replay.py`), and it sets par. `repeat t` is one step. Style asks only for what the introduction tells the player to do, never for what only a hint says (`gen.py`).
- The person of a world explains it at the first talk (`sv.met`), then gives hints. Those who block a road wait to be spoken to (`near` in `world_map`).
- Cheat mode, of a file for good (`FL_CHEAT`, `cheat_on`): in the second file only, DOWN DOWN LEFT LEFT DOWN LEFT DOWN LEFT before the house (`cheat_key` in `src/gb/reveal.c`), with a sound and sparkles. An arrow that leads nowhere then wins the world or level on whose circle the hero stands (`cheat_world`, `cheat_win`); Fermat's
  Last Theorem only when all the rest of Power World is perfect. A dot in the lower right corner of every screen shows it: sprite 39, put there at every refresh (`vbl_split`). Its tile is another one on every kind of screen
  (`mark_set`, `mark_text` in `src/gb/rows.c`): whoever hides or clears sprites or uses tiles 255, 157 or 224 has to think of it. The credits have none. No files are made in advance any more.
- The region of proportional text (`vw_a`, `vw_n`) belongs to the screen being made; what is on the screen is `vs_a`, `vs_n`, taken over
  by the interrupts between two pictures. `flush()` blanks the old and the new place while the region moves. Interrupts must not wait: the
  music's tick lets the raster interrupt in (`snd_lock`), so do not wrap long work in CRITICAL.
- The builders show the context of the goal below the term (`view_ctx` in `src/gb/view.c`); inputs are chosen in the list below it: a number or theorem, the hypotheses, `_` (`input_item`).
- In the tactic builders A runs what is there and START adds inputs. `rw` grows with the Tutorial (`RW_*_LEVEL`, `knows` in `src/gb/main.c`), and
  induction asks for "generalizing" from `GEN_LEVEL` on.
- Algorithm World (`W_ALGO`) is optional: no world requires it (`replay.py`). The reference proofs, and so the pars, may use it all the same.
  What is done of it can be used in every world after Implication World (`avail_item`).
- The library (`house_list` in `src/gb/house.c`), also in the level menu: tactics, theorems by world, definitions. What is not equipped is in `away`, `away2`
  of the save (`AWAY_*`), a world's switch apart from the marks of its theorems. `build_rules` and `build_tactics` put it behind the rest, and the choosers show
  it after "More..."; a world's own theorems are always in sight there (`lemma_away`). Only the lists care, never a tactic. The marks have one bit left: `gb_library.py`.
- Retiring (`retire` in `src/gb/house.c`, `src/gb/generated/retire.h` from the end of `gen.py`): when a complete world is left for the first time (`fresh` in the save), theorems
  whose last use was in complete worlds are put away, silently. `BASICS` never retire, nor what the Temple needs. A retired
  theorem is still in "More...", in its own world and in the library. Older files catch up when they are read. Tactics do not retire: `gb_retire.py`.
- The tactic list has rows of variants (`TAC_GROUPS` in `gen.py`, `src/gb/generated/tacrows.h`): left and right turn them (`turn` in `src/gb/main.c`), a level that brings a tactic
  begins with it, and the choice stays until the level ends: `gb_rows.py`. In a list of theorems left and right go to the first or last one in sight, then to the end of the list,
  then open "More..."; SELECT tapped turns the direction of `rw` and `simp`, held it opens the help page: `gb_pick.py`. In the list of tactics SELECT opens the help page (`doc_fn`).
- Drafts (`src/gb/draft.c`): "Save and leave" keeps the steps of an unfinished proof, one draft per level and file, in bank 1 of the cartridge RAM (all files together; the oldest goes when it
  is full). Only leaving saves, not every step. Entering the level makes the steps again (`resume` in `src/gb/main.c`); each has a check sum of the state after it. A new tactic with inputs must be
  added to `step` in `draft.c`. `DRAFT_SIG` (`gen.py`) drops the drafts when tactics, theorems or levels change. On the map such a level has three dots. `gb_draft.py`, `gb_monkey.py`.
- Limits: ten hypotheses, five goals, 64 steps of undo; the log keeps 128 lines; the counter of steps stops at 255. Only the first goal is in the work RAM. The others wait in bank 0 of the
  cartridge RAM (`WG` in `src/gb/engine.h`): what goes there switches the cartridge RAM on, `execute` switches it off. Undo has banks 2-8 and 10-13 (154 goals), the log bank 14 (`src/gb/shop.c`, `src/gb/view.h`). Bank 15 has the
  user's sandbox files: never touch it. `gb_limits.py`.
- In the log `have h : P` ends in `:= by`, and what proves P is indented (`log_step`); no other step does that.
- Texts write `cases h`, `induction n`, `strong_induction n` without `with ...`, as the game chooses the names (`gbify` in `gen.py`).
- A level's first screen comes in from above and below (`enter_proof` in `src/gb/rows.c`): a table for each picture, read by the raster interrupt (`split_on` 3). No change in line 0 or behind the last line.
- `intros` (`t_intros` in `src/gb/engine.c`) is all of it or nothing, and stops at `≠` and `¬` as Lean's does. Everything in `src/gb/elab.c` that calls `unify` works in cartridge RAM: enter through `ENTER`/`LEAVE`.
- `clear` is free: it has a line in the log, but is no step (`free_steps` in `src/gb/main.c`). `repeat rw` is `repeat` and `rw` in one entry (`TAC_RRW`), left of `rw`. `specialize` is
  taught in the first level of the Temple; its style bit is that of `rfl` (`TBIT` in `gen.py`), as there are no more bits. All three, `simp_all` and ¬: `gb_newtac.py`.
- `P → False` is always shown as `¬P` (`pr` in `src/gb/builder.c`, `show` in `eng.py`); inside it stays an implication.
- `exact?` and `apply?` only find (`x_search`, up to 8, in `src/gb/shop.c`); the player chooses, with the state after it in sight (`search` in `src/gb/main.c`). What is run
  and counted for style is the `exact` or `apply` that was chosen. The tests find a tactic by what is
  on the screen (`choose_tactic` in `drive2.py`).
- Perfect levels and worlds: a black disc of ten pixels. Its middle is the tile `MT_PERFECT`, its edge four sprites (`rims_show` in `src/gb/world.c`, sprites 12-27),
  which every panel, menu and text screen over the maps has to hide.
- Every file has its own settings (`R_OPTS` in `src/gb/saves.c`; the font size is `AWAY_SMALL`). Those of the file played last are at 0xA000, too, for the title and the files (`opts_file` in `src/gb/menu.c`). A new game begins with a clean slate:
  `slot_erase` clears all of a file (not the sandbox's folders, which belong to the cartridge), and in an erased file a new game must be the same, byte for byte, as in a new cartridge: `gb_clean.py`.
- The bar of the results screen grows in the vertical blank (`bar_vbl` in `src/gb/common.c`), a pixel in every frame; the number, the steps and the style marks
  are drawn beside it in small pieces (`count_up`, `big_step` in `src/gb/results.c`).
- The results screen draws into the font's tiles; load the font again afterwards, with the display off.
- One always enters a world by the door; the direction pressed twice makes the hero run (`fast`).
- Blank the palette before the tile mode changes (`blank()` in `src/gb/world.c`), or the old picture shows as letters: `gb_glitch.py`.
- Error messages belong in `src/gb/msgs.c` (bank 0), never as literals in a banked file; at most 20 letters.
- Style: what a level's text explicitly asks for must be needed for full style. Most follows from the solution and the text (`gen.py`); what does
  not is in `RULES`, `MUST` and `FREE` there and checked in `style_features` (`src/gb/house.c`): `gb_style.py`.
- On the island (`src/gb/world.c`): Gregor blocks the road to Advanced Multiplication World and says what is missing; later he stands beside it (`gnode`, a stop on the
  road; the hero always stops there, and only A makes him talk). He takes the step aside when the clouds part (`gregor_aside`; his four tiles are kept out of that
  step's script in `gfx_maps.py`). He and Herr K. turn to the left while they talk to the hero beside them (`LEFT` in `src/art/people.py`). The dog after Addition World and Claude after the Temple stand on the road when the hero
  comes out, speak once and go off along the road (`visitor_here`, `visitor`, on what `retire()` says has just been completed). Up there tiles are scarce: these figures have four tiles, and their portraits go into slots that are free at the moment, above the panel and behind it, so that it slides away whole (`tight_talk`; `gfx_maps.py`
  makes sure of 20). Beside Gregor the hero looks at him. On the first way up to Divisibility World Gregor runs after the hero (`gregor_runs`; `FL_GREGOR` in `sv.flags`: a test that walks there meets him). The reference proof of a level (`replay.run_level`) is the official one (`run_given`) with `repeat` for what is there several times (`par.py`), and its length is par; what a level needs, its style and what retires go by the official one. The first entry into a world (its bit in `sv.met` not set, world not complete): its text slides up (`help_rises`): test saves need those bits. What Herr K. and Gregor say by chance: `SAYINGS_K`, `SAYINGS_G` in `npcs.py`, `src/gb/sayings*.c` (generated); one screen each, own words, never a translator's. A new game begins under clouds (`all_clouds`, `clouds_leave` in `src/gb/reveal.c`; the last move of `gfx_maps.py`, `beginning()` in `src/art/island.py`). `gb_visit.py`. Claude is a floating starburst with fixed eyes.
- The sandbox has 7680 terms (`SB_MAX_NODE`; the files are in the rest of its last bank). Its largest example takes 3731.
- SDCC compiles `f(...) >> k` and some sums of `uint8_t` and `uint16_t` wrongly (the value is lost): put the result into a variable and shift that in a loop, or use pointers, and test with values in every slot.
- The sandbox's stack lies over the data of everything linked between `main.c` and `sb_mem.c` (`SOURCES` in `src/gb/build.py`). What the sandbox itself uses of the game (`rows.c`, `view.c`) must be linked
  after that. `gb_sandbox.py` checks all its examples and compares the messages with the Python reference; `gb_folders.py`: the user's folders and files (bank 15).
  What the sandbox is (SELECT on its circle and in the list of files) is one text, `TEXT_SANDBOX` in `gen.py`; inside the sandbox `src/gb/sb/sb_doc.c` shows it, as the game's pager would write over the stack.
  `gb_library.py`: long files of the library lie in the ROM in pieces of up to 226 tokens; the editor holds three of them and changes them near their ends (`ed_window` in `src/gb/sb/sb_ui2.c`), so they look like one file.
- The sandbox has the tactics that the reference proofs use (`src/reference/sandbox/auto.py`, twin `src/gb/sb/sb_auto*.c`, `sb_simp.c`): tauto, decide, simp, simp_add, by_cases, contrapose, strong_induction,
  `apply ... at`, `cases`/`induction ... with names`. Not claude, xyzzy, ring, norm_num, simp_all, exact?, apply?, rwa, obtain. They build proof terms directly, as going through the elaborator is far
  too slow. Exactly Lean's axioms: propext, Quot.sound, Classical.choice (and sorryAx); em and funext are proved from them. `gb_sbtac.py` compares with the Python reference.
- The folder Levels of the sandbox: `src/reference/sandbox/gen_levels.py` writes the reference proofs of each world to `src/reference/sandbox/levels/` (Fermat's Last Theorem is sorry). They are modules as well, in ROM without
  the proofs. After a change of levels: gen_levels, gen_sbenv, gen_sbfiles, `src/reference/sandbox/tests/run_tests.py`, `gb_sandbox.py Levels` (20 minutes). After a change of tokens: gen_sbtok, and
  `fs_convert` for the user's files.
- The sandbox is sold by the man on the road stub before its clouds (`sandbox_man` in `src/gb/world.c`, `SB_PRICE` and `FL_SB` in
  `src/gb/save.h`), once every level but Fermat's Last Theorem is done. The hero stays where he is meanwhile (`near` without a `guard` in `world_map`), until an arrow takes him to the sandbox or back to the crossing.
- `term_builder` (`src/gb/builder.c`) builds numbers and statements from the outside in, offers only what fits the next gap, and is done when there
  is none. SELECT copies a statement of the context or a part of it (`copy_part`); it is one entry for B. Numbers from 10 on are entered digit by digit (`T_DIAL`), up to 999. Players
  can write any quantified statement, so every tactic must keep bound variables apart (`avoid_capture`, `apart`): run `tests/fuzz/engine`.
- Every screen has a dark title bar and a dark footer (`keys()`): "A:" "B:" "SEL:" "START:" in a string become button
  icons. Windows use the fine double rule (`frame()`).
- Interrupts: PyBoy's timing never varies, so a race does not show in the ordinary tests. An address that an interrupt reads is only written in `CRITICAL`; `gb_race.py` strikes at exactly
  these places and at random ones. Bank 0 is almost full; `src/gb/build.py` says so when it overflows (the ROM would crash at once).
- The title screen: `gen_title.py` makes the data (pictures in `src/art/title.py`), `src/gb/title.c` plays it, `split_on` 2 in `src/gb/common.c` scrolls its four strips. The code that runs up
  the screen is every level with its proof, without a gap and over and over, from Addition World on (Tutorial World comes last): `src/reference/sandbox/title_code.py` lays `src/reference/sandbox/levels` out for 20 characters. Run alone, it has the sandbox's
  Lean check the result (real Lean takes it, too). After a change of levels: `gen_levels.py`, then `gen_title.py`. The code moves one pixel in every frame, always. `gb_title.py`
  (with 11500 as its argument: the whole round).
- The file picker (`src/gb/files.c`) belongs to it: the same clouds, letters and strips; its pictures are in `src/gb/generated/filedata.c`, also from `gen_title.py`.
- Syntax highlighting (`rows()` in `src/gb/rows.c`, `OPT_PLAIN` switches it off): names, the goal and tactics are black, statements and inputs grey. Two shades (`vw_want` 2) need 240 tiles, so
  the inverse font is gone meanwhile: `flush_b` inverts whole rows by their palette and gives odd letters one of 16 tiles. `scr` still holds what is meant, and the tests read that.
  Everything outside a proof sets `vw_plain` before `vw_begin`. `gb_syntax.py`.
- Code in texts is black, the words around it grey (`shade.py`: bit 7 of a letter means grey; `vw_want` 3, where a grey font takes the place of the inverse one). With the setting off
  `text_copy` drops the bit.
- The drawing of formulas and texts is spread over `src/gb/view.c`, `rows.c`, `page.c` (whole pages) and `face.c` (portraits, typed talk), as the banks are small.
- An input in the term editor is what the player chose, even if it does not fit (running it is an error), and `_` is always in the list.
- `src/gb/view.c` draws formulas as proportional text, `src/gb/common.c` shows them with raster interrupts (`vw_on`). With the small font (`font6.py`,
  lines of 7 pixels; `tile_font` is its companion for everything on the 8 x 8 grid) the region has more lines than rows: use `vw_last`, never a constant. `vw_page` (`src/gb/page.c`) sets whole pages of text with it.
- START on the world map, in the worlds and in the house: `map_menu` (`src/gb/menu.c`) lays the window over the picture, which does not move, and
  borrows tiles that the visible part does not use; they are saved behind the map's cells and put back. The settings (`opts`) are there, too.
- Every wait or animation must respect `SKIP` (`pause_for()`, fades, walks, panels, typed texts), and look at it in every step: A during an animation makes it true (`anim()` in place of `wait_vbl_done()`, or `hurry()`) until the next `getkey` or
  `wait_release`. So that press does nothing else: a test waits for the end of an animation before it presses A. START does what A does in lists, menus and texts, except where it has a function of its own; the hints on the screen name A only. `gb_hurry.py`.
- The shop lists everything: the first batch that is not for sale by name, later ones as ????? (`shop_batch` in `src/gb/shop.c`). A new tactic for sale is announced on the map (`shop_known`). Left and right go as in the lists of theorems.
- A talk's pages ('|', or the lists in `npcs.py`) are joined while there is room: nobody presses A for text that would fit.
- `eng.py`, `lean.py`, `replay.py`: Python model of the game's engine; `replay.py` checks every official solution.
- `src/reference/sandbox/`: Python reference of the Lean sandbox (kernel, elaborator, tactics), its library and files.
- `web/`: the browser version: `template.html`, fonts, licences; `python3 -m web.build_web` puts the ROM and binjgb into `docs/index.html`, which the workflow puts on GitHub Pages. Run it for every release. It also makes `docs/trailer.html`, the trailer's page, from `trailer.html` (its still: `python3 -m trailer.make stills`). `docs/screenshots/` are the README's pictures.
- `python3 -m tests.debug_at` replays every level on the emulator and compares states with the Python model.
- `gb_neg.py`, `gb_shop.py`, `gb_shopui.py`, `gb_normnum.py`, `gb_migrate.py`, `gb_claude.py`, `gb_map5.py`:
  targeted emulator checks. `gb_saves.py`: unknown contents, damage, switching off, undo and sandbox beside the files. `gb_house.py`: hints, medals, the rooms, statistics, saves. `gb_music.py`: which song plays where, and map walks.
  `gb_cheat.py`: cheat mode and its mark, and `rw` forgetting its direction. `gb_record.py DIR [SECONDS]` records every song.
- `gb_menu.py`: the menu over the map (every tile comes back), its screens, the settings, new tactics in the shop, the shop's list.
- `gb_have.py`: the statement builder with its copying helper, and proofs with quantified statements.
- `tests/fuzz/engine/run.sh [N] [SEED]`: random quantified statements through every tactic of `engine.c` and `elab.c` on the host; a step must
  be sound in Z/2 and Z/3 and give the same result whatever the bound variables are called.
- `tests/fuzz/engine/run.sh dump`, then `LEAN=... python3 -m tests.fuzz.engine.against_lean N SEED [aimed] [-v]`: random steps of the engine against the real Lean, goal by goal. After every change of `engine.c` or
  `elab.c`: no ONLY THE ENGINE, no DIFFERENT (but for contrapose, whose command there only checks that it is sound). `aimed.py` makes states in which the step has something to do.
- `gb_ends.py`: the screen after a level, and `decide` failing. `gb_results.py`: the same screen for every level and outcome.
- `gb_glitch.py`: no flashes when the screen changes. `gb_flicker.py`: every scan line of every frame inside a level. `gb_features.py`: what the
  Tutorial unlocks of `rw`, the buttons of the builders, `rwa`, the two windows of the proof view, running. `gb_basic.py`: assumption, contradiction, obtain.
- `gb_help.py [LEVEL ...]`: the help of every level, told completely by the right person, and buying a hint.
- `gb_roam.py`: random buttons outside the levels and in the sandbox. `tests/fuzz/engine/compare.py SEED N`: the engine in the ROM against the same code here. `tests/fuzz/strict/make.py DIR` builds a strict
  emulator; run any test with `PYTHONPATH=DIR` and then `tests/fuzz/strict/report.py`.
- `getkey` gives one button at a time, the arrows first. The rest comes with the next call.
- `gb_draft.py`: drafts; with numbers: these levels, each left before its last step and entered again (all of them take 20 minutes).
- The last scene (`src/gb/finale.c`, pictures and tables from `gen_finale.py`): once Fermat's Last Theorem is proved and the hero is back on the island at Power World's door, Claude speaks (`visitor` in
  `src/gb/world.c`), leaves, and `credits()` rolls the text in `gen_finale.py` (Computer Modern; the tiles for the letters in sight are counted there). It sets `FL_FINALE` first and ends with a restart into the title. From then on Claude lives in the house (`src/gb/rooms.c`).
  The hero, the dog and Claude walk in front of the people: their shapes are cut out of the people's tiles (`guests()`), as a Game Boy puts the sprite further left in front. The loop must stay within one picture. Text, way, people and their feet go by one clock (`BEAT`, `step`): people in every
  fourth picture, letters in the others; what is not ready stops all of them. Tiles of the sky go through `sky_tile()`: `set_bkg_data` depends on the line that is being drawn. The licence is the original's (Apache 2.0, `LICENSE`). Worlds of ours are never credited to the original's authors.
  `gb_finale.py`; `gb_finale.py film DIR` saves the pictures. A test save with that level done and Power World as the last one needs `FL_FINALE` (0x8000 of `met` in an NGBG file), or the scene begins.
- `gb_npc.py`: every page the people say, the man before the sandbox, the dog, and no diagonal steps in the house.
- `gb_maps.py`: walks every map, plays every step of the clouds, and compares the screen with the picture, pixel by pixel.
- `gb_monkey.py SEED SECONDS`: random buttons in random levels, with checks of the state, the screen and the stack; for a hunt, not in the suite.
- `gb_stack.py`: how much stack is left (keep 60 bytes or more). `gb_timing.py`: the waits a player sees, in frames;
  `gb_prof.py` shows where one of them goes.
- `tests/fuzz/`: `python3 -m tests.fuzz.make_host`, then `fuzz_norm.py SEED` / `fuzz_ring.py SEED` check norm_num and
  ring (compiled from src/gb/shop.c for the host) against brute-force evaluation: they must never prove a false goal.
- `python3 -m src.reference.sandbox.tests.run_tests`: sandbox reference tests.
- The sandbox against Lean: `tests/fuzz/lean/cases.txt` holds unusual commands. `tests/fuzz/lean/compare.py CASES` runs the reference and the real Lean (LEAN=the program) and prints where they differ;
  `gb_corpus.py [FROM TO] [-v]` runs the Game Boy against the reference (CASES=another file); `tests/fuzz/lean/mutate.py SEED N` makes new cases by changing these at random. A change of the
  sandbox goes into the reference first, then into C. Nothing that Lean refuses may be accepted. What stays different: no `▸`, `subst`, `.ctor`, `| _ =>`, `[1, 2]`, `{ }` blocks,
  patterns in `fun` and `have`, default arguments, autobound names, `cases h : n`; termination only by structure on one argument; `cases` only with indices that are variables or
  constructors; `simp [f]` does not unfold f; `have h : T` without `:=` is accepted (as in the original game), and `∀ x y, x + y = y + x` takes Nat.
