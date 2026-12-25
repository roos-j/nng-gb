import Game.Levels.Divisibility.L01dvd_refl
import Game.Levels.Divisibility.L02dvd_zero
import Game.Levels.Divisibility.L03dvd_mul_right
import Game.Levels.Divisibility.L04eq_zero_of_zero_dvd
import Game.Levels.Divisibility.L05dvd_trans
import Game.Levels.Divisibility.L06dvd_add
import Game.Levels.Divisibility.L07dvd_one
import Game.Levels.Divisibility.L08dvd_bounds
import Game.Levels.Divisibility.L09dvd_antisymm
import Game.Levels.Divisibility.L10dvd_add_right
import Game.Levels.Divisibility.L11fact_ne_zero
import Game.Levels.Divisibility.L12dvd_fact

World "Divisibility"
Title "Divisibility World"

Introduction
"
In this world we define what it means for one number to divide another,
and prove the basic facts about divisibility.

`a ∣ b` (read \"`a` divides `b`\") means `∃ c, b = a * c`.
The symbol is a tall thin bar, not the letter `l`.
"
