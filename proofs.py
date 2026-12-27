"""Official proofs that the game's own texts give away (after the victory, or hint by hint) and that differ from the proof in the level's source: they
are the official ones here, for par as for the tests. `repeat t` is one step. A proof does not count while it needs something that is not there yet:
`repeat rw [add_zero]` after Adding zero, for repeat comes a level later. replay.py checks that every one works and that its lines are in the level's texts."""
PROOFS = {
    ('Tutorial', 8): 'nth_rewrite 2 [two_eq_succ_one]|rw [add_succ]|rw [one_eq_succ_zero]|rw [add_succ, add_zero]|rw [← three_eq_succ_two]|rw [← four_eq_succ_three]|rfl',
    ('Multiplication', 8): 'rw [mul_comm, mul_add]|repeat rw [mul_comm c]|rfl',
    ('Implication', 2): 'repeat rw [zero_add] at h|exact h',
    ('Implication', 7): 'intro h|repeat rw [← succ_eq_add_one] at h|apply succ_inj at h|exact h',
    ('Implication', 11): 'intro h|rw [add_succ, add_succ, add_zero] at h|repeat apply succ_inj at h|apply zero_ne_succ at h|exact h',
    ('AdvAddition', 2): 'repeat rw [add_comm n]|exact add_right_cancel a b n',
    ('AdvAddition', 3): 'nth_rewrite 2 [← zero_add y]|exact add_right_cancel x 0 y',
    ('LessOrEqual', 3): 'use 1|exact succ_eq_add_one x',
    ('Algorithm', 2): 'repeat rw [add_assoc]|rw [add_left_comm b c]|rw [add_comm b d]|rfl',
}
SHOWN_LOOSELY = {'rfl', 'exact h', 'intro h'}       # what a text says in words, or that goes without saying
