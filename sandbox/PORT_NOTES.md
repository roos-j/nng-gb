# Sandbox: Lean on the Game Boy — status notes

## Layout
Python reference (sandbox/*.py): kernel (kernel.py, inductive.py, nested.py, quot.py), elaborator
(elab.py, commands.py, match.py, meta.py), tactics (tactic.py, rewrite.py, cases.py), aux defs (auxdefs.py),
equation lemmas (eqns.py), pretty printer, parser (syntax.py), token files (tokens.py).
Library: sandbox/lib/*.lean. Tests: `python3 sandbox/tests/run_tests.py` (all pass).

Generators:
- `python3 sandbox/gen_sbtok.py` -> gb/sb/sbtok.[ch]: the token table from tokens.py. Saved files hold token numbers.
- `python3 sandbox/gen_levels.py` -> sandbox/levels/*.lean: the game's worlds with the reference proofs.
- `python3 sandbox/gen_sbenv.py` -> gb/sb/sbenv.[ch], sbd_*.c: the built-in library (Prelude, Logic, Nat,
  MyNat, Arith, Game, the worlds) checked by the Python kernel, as ROM nodes/decls (banks 43-49) without the
  proofs of theorems (nobody unfolds them), what is visible after an import (`sb_mod_mask`), and for each
  declaration the axioms it rests on (`sb_decl_ax`, for #print axioms), name->decl table, decl->module table, a ROM name hash table
  (`sb_name_hash`, 1024 slots, same hash as sb_core.c), notations, `N_xxx` defines for well-known names.
  Delete gb/sb/sbd_*.c before regenerating (the chunk count can change).
- `python3 sandbox/gen_sbfiles.py` -> gb/sb/sbfiles.c (bank 29: tables and data) and sbfiles_16.c ... (more
  data banks: `DATA_BANKS`): the built-in files of the file manager, each with its ROM bank in `sbf_bank[]`.
  The `Basic/` folder holds the library modules a file can import (Prelude, Logic, Nat, MyNat, Arith;
  long ones lie there in pieces, which the editor changes while one scrolls), followed by the
  Levels folder (`SBF_NLEVELS`), then the examples at the top level: Features (every feature
  once, as short as can be; files/Features.lean) and LittleFermat.
  gb/sb/sbtestdata.c (bank 40) is for the test ROM only.

## Arith and LittleFermat
sandbox/lib/Arith.lean is a small "mathlib", checked offline and stored in ROM like the Prelude: semiring
laws, order, divisibility, division with remainder, binomial coefficients with (k+1)C(n+1,k+1) =
(n+1)C(n,k), partial binomial sums `bsum` and the binomial theorem for (a+1)^n, primes and Euclid's
lemma in the form needed (`euclid_aux`, by strong induction through a bound), plus a few ring-bookkeeping
equations stated exactly as the Fermat file uses them. Importing a ROM module costs nothing on the
Game Boy (it only sets a visibility bit; Arith also makes Nat visible).
sandbox/files/LittleFermat.lean (382 tokens, one file part) proves on the Game Boy: p ∣ C(p,k) for
0 < k < p, the middle of the binomial sum is divisible by p, and Fermat's little theorem
a^p ≡ a (mod p) by induction on a. It checks in about 60 s on the Game Boy (3621 frames in the test ROM,
~70 s in the full game); Python: 0.9 s.
Speed rules learned on the way (each costs seconds on the Game Boy):
- every declaration has a fixed cost of ~3-4 s (elaboration, kernel check, arena compaction): fewer decls;
- each rw step costs ~2-4 s (kabstract, motive inference, Eq.mpr in the kernel): move pure ring algebra
  into ROM lemmas and apply them with exact;
- avoid definitional unfolding (rfl on recursive definitions, literals vs succ, `0 < n` as `0+1 ≤ n`):
  state the needed facts as ROM lemmas with the exact shapes (lt_succ_self, zero_lt_succ, ...);
- give rw lemmas all their arguments, and `show` the beta-reduced goal after `exists`.
- gb/sb/sbtok.[ch]: the fixed token table (from sandbox/tokens.py).

## C side (gb/sb), banks
| bank | file | contents |
|---|---|---|
| 0 | sb_mem.c, sb_uimem.c, sb_enter.c | node reads, ROM copies, sb_fail/longjmp, string wrappers, stack switch |
| 23 | sb_core.c | arena + hash-consing, names, levels, exprs, lctx, env (ROM + user decls, module visibility) |
| 24 | sb_tc.c | kernel type checker (infer/whnf/defeq, native Nat incl. big literals) |
| 25 | sb_decl.c | compaction, decl records, sb_add_decl |
| 26 | sb_ind.c | inductive types (single, with params/indices), recursors |
| 27 | sb_ui.c | UI: glyphs, editor rendering/cursor/edits, sb_main |
| 28 | sb_parse.c, sbtok.c | tokens, parser (column sensitive), expected-next, token editing/saving |
| 29 | sbfiles.c | built-in files |
| 30 | sb_meta.c | metavariables (trail-based), instantiation, unifier |
| 31 | sb_out.c | message log, pretty printer |
| 32 | sb_elab.c | term elaborator |
| 33 | sb_tac2.c | tactic-state helpers |
| 34 | sb_tac.c | tactics |
| 35 | sb_cases.c | cases/induction/injection |
| 36 | sb_rw.c | rw/nth_rewrite/unfold, kabstract, equation lemmas |
| 37 | sb_match.c | match compilation, structural recursion (brecOn) |
| 38 | sb_aux.c | casesOn, below, brecOn, noConfusionType, noConfusion |
| 39 | sb_cmd.c | commands, session, imports, #print axioms |
| 45 | sb_auto2.c | by_cases, contrapose, strong_induction, apply at, elimination of MyNat, order of overloads |
| 46 | sb_simp.c | simp, simp_add |
| 47 | sb_auto.c | tauto, decide, numbers |
| 41 | sb_big.c | Nat literals up to 2048 bits |
| 42 | sb_ui2.c | UI: file storage, file manager, next-token menu, name entry, running, messages |

## Memory
SRAM (128 KB): bank 0: game saves 0xA000, lctx 0xA800, tc caches 0xB800, env cache 0xBE00, permanent big
literals 0xBF00, sandbox resume marker 0xBFFE; banks 1-9 node arena (9216 nodes); bank 10 meta tables
(384 mvars, level mvars, delayed, postponed, trail) + bignum area 0xBA20; banks 11-12 hash table;
bank 13 user names + decl records; bank 14 syntax arena 0xA000 + token buffer 0xB000 (680 tokens);
bank 15 file storage 0xA000-0xB713 (`sb_ui.h`: 'S' 'G', up to 20 files of 17 bytes each with the number of its folder, 8 folder
names, then the files; `fs_convert` takes over the 'S' 'F' format without folders of builds up to 73), message log 0xB714, error scratch 0xBF00.
In a level of the game banks 1-13 hold the undo snapshots and bank 14 the log of the steps; the sandbox makes its banks anew when it starts.

WRAM: all sandbox state (SbStatics: SbVars, Sess, EdState, union{inductive checker, elaborator, UI
scratch}) sits at the start of the mode memory MM (modemem.h, defined first in main.c). The sandbox
stack starts at `sb_data_start` (first sandbox data symbol) and grows down over the data of the game
modules linked between main.c and the sandbox (level engine, world map, ...) and the rest of MM:
~4.4 KB. rows.c and view.c have to be linked after sb_mem.c, because flush() writes to their data: in earlier builds (73 at least) they were
not, and a deep proof lost its return address ("unknown command"). Leaving the sandbox does a warm restart (`reset()`); world.c sees the SRAM resume marker and
returns to the sandbox node on the world map.

Rules learned the hard way:
- Only bank-0 code may switch ROM banks to read ROM data; string literals live in their file's bank:
  never pass them to BANKED functions in other banks (use the NONBANKED wrappers: name_find/intern,
  nm_join_s, out_str, el_err_e, ui_put/ui_status/ui_help).
- `sb_keep` (inside every sb_add_decl) compacts the arena: any node not passed as a root is invalid
  afterwards, so aux definitions/equations/projections are rebuilt from scratch after each add.
- Errors: SB_TRY at top level, SB_CATCH_BEGIN/ELSE/END for nested handlers (no sb_fail in ELSE).
- Kernel recursion depth: big locals (Decl, arrays) live in non-recursive helpers or in SBS scratch.
- The mode memory is garbage on entry: sb_init/sb_main clear the sandbox state.

## Tests
- Kernel: gb/sb/build_test.sh + run_test.py (212/212 built-in decls re-checked).
- Parser: build_test2.sh + run_test2.py (token files parse like Python).
- Elaborator: build_test3.sh + run_test3.py (prints per-file end times in frames): files/LittleFermat.lean,
  tests/*.lean and lib/{Logic,Nat,MyNat}.lean elaborated on
  the Game Boy: same results as Python except nested inductive types (not supported in C: `Tree` in
  features.lean) — 0 errors in Logic/Nat/MyNat, the 7 negative cases rejected.
- Debug helpers: dbgsp.py (stack walk at low SP), dbgring.py (unifier event ring, SB_DEBUG builds),
  gbdec.py (decode nodes/names from PyBoy memory).

## Tactics of the game (build 75)
- `import Game` (every world does) sets GAME_MODE: rw and use do not try rfl at the end, as in the original.
- MyNat numbers are `MyNat.ofNat lit`; decide and tauto calculate with ofNat_add, ofNat_mul, ofNat_pow, ofNat_ne and native
  Nat literals, never by unfolding.
- tauto is a tableau over linked lists of (proof, statement). simp matches one way without the unifier unless levels are open.
- Overloaded operators try the type of their leftmost part first (`el_likely`): else nested sums double the work each time.
- "Check theorem" believes the theorems before the cursor (`SS.only`): they become axioms for this check.
- `K_...` in sbtok.h and the kinds of declarations in sb.h share a prefix: the word axiom is K_KW_AXIOM (as K_AXIOM it broke
  every axiom command).
- Times on the Game Boy: a world 40 to 170 s, a rewriting step about 1 s, a theorem at least 1.5 s.

## Not done / limitations
- Mutual and nested inductive types (Python kernel supports them; C kernel: single inductives only).
- Elaboration is from scratch on every check (no incremental re-use); MyNat.lean takes minutes.
- Pattern numerals must fit 16 bits; at most 8 constructors / 6 fields per inductive type in C.

## Fixed in the Divisibility/Prime update
- The name hash (512 slots in SRAM) used to hold the ROM names too; with ~400 ROM names it filled up after
  a few hundred user names and lookups looped forever. ROM names now have their own hash table in ROM,
  the SRAM table only holds user names (at most 384), and both lookups are bounded.

## Level game: tactic shop and strong_induction (not sandbox code, recorded here for the bank map)
- New core tactic `strong_induction` (engine.c `t_strong`, eng.py `tac_strong_induction`, replay handler):
  keeps the goal and adds `ih : ∀ m, succ m ≤ n → (hyps mentioning n →) P m`. The Temple of Primes now has
  one strong-induction level for `exists_prime_factor` (97 levels; NGB3 saves migrate to NGB4 in shop.c).
- Shop tactics (indices NCORE_TAC.. in GB_TACTICS, bit k of Save.shop): constructor, exfalso, norm_num,
  push_neg, ring in gb/shop.c (bank 14, also the save I/O and the shop screen); exact?/apply? search in
  main.c (`x_search`, tries apply with every rule, restores from the step's undo snapshot). They never
  count for style and set F_SHOP (no under-par bonus, no PERFECT). Tests: gb_shop.py, gb_shopui.py, gb_migrate.py.
- Text now uses banks 4-7, 11, 19 (TEXT_BANKS 4,5,6,7,11,19,20,21). Banks 1 and 2 are nearly full (10/55 bytes free).
- Step list: shop.c keeps each step's Lean-like text in cartridge RAM bank 0 (0xA400, 25 x 40 chars) and adds it under
  the goal (`steps_view`); main.c's `term_text` renders the term. Text pages use `MM.p.vlines` as their buffer (frees
  420 bytes of WRAM for the stack; deep `have :=` terms overflowed it before).
- Worlds open by themselves (prerequisites complete); coins only buy shop tactics. Save NGB5: NGB4 `spent` is recomputed
  from the owned shop tactics, older saves get 0. `done[i] == 2` marks a perfect level (double check, map badge MT_PERFECT).
- Fermat's Last Theorem only falls to the `claude` shop tactic (999 coins, after every other level); world completion
  ignores FLT. The shop is a building above home (LM_SHOP).
- World map speed: landmarks get fixed tile slots only if every group of landmarks within 22 rows fits in LM_SLOTS
  (188 tiles); otherwise slots are shared and tiles reload while walking (stutter). The shop is drawn on the 8-pixel
  grid (18 tiles) to fit. compute_map builds road masks in one pass over the roads (no per-cell edge scan) and hash()
  uses shifts instead of multiplies: a map rebuild takes ~180 frames instead of ~260.
- Audit (Dec 6): text-page titles/footers passed as string literals from other banks showed garbage; show_text_id is
  now a bank-0 wrapper that copies them to RAM. The proof view lines are cached (vl_ok) so menus open faster. exact?/apply?
  skip statements whose conclusion cannot match (equation vs not) and only restore the snapshot when needed (~2x faster).
  norm_num, ring and push_neg are fuzzed against brute-force evaluation (fuzz/). The Lean level files of the new
  worlds now define dvd, factorial (fact_zero/fact_succ), prime (reducible, as the game's tauto unfolds it) and the
  strong_induction tactic (MyNat.strong_rec + macro); they have not been compiled with a real Lean toolchain here.
