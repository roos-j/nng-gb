import Nat
-- each of these must be rejected
theorem bad1 : 2 + 2 = 5 := rfl
theorem bad2 (a b : Nat) : a + b = b + a := by rfl
theorem bad3 (p q : Prop) (hp : p) : q := hp
def bad4 : Nat → Nat
  | n => bad4 n
inductive Bad5 where
  | mk : (Bad5 → Nat) → Bad5
theorem bad6 (n : Nat) : n = n + 0 := by
  rw [Nat.zero_add]
theorem bad7 (h : 1 = 2) : False := by
  exact h
