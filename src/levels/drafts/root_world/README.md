# Root World (draft, not in the game)

A world after the Temple of Primes, seriously hard.

- Final boss: the square root of a whole number is whole or irrational. The irrationality of √2 is a level of its own.
- Place: a Greek amphitheater. Person: Hippasus, who says that he was drowned for this.
- Levels so far:
  - `mul_le_left_cancel`: if `a ≠ 0` and `a * b ≤ a * c` then `b ≤ c`. Tools: `le_total`, `le_antisymm`, `mul_left_cancel`, `mul_le_mul_right`; 10 steps.

Nothing here is read by `extract2.py` or `gen.py`. When the world is made, its levels go into `src/levels/mk.py`.
