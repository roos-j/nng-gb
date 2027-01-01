import Prelude
#eval 17 / 5
#eval 17 % 5
#eval 2 ^ 100
#reduce Nat.divAux 7 7 2
#check fun (n : Nat) => n + 1
example : 2 + 2 = 4 := rfl
theorem t1 (a b : Nat) (h : a = b) : b = a := h.symm
theorem t2 (p q : Prop) (hp : p) (hq : q) : p ∧ q := ⟨hp, hq⟩
theorem t3 (n : Nat) : n + 0 = n := by rfl
theorem t4 (n : Nat) : 0 + n = n := by
  induction n with
  | zero => rfl
  | succ k ih => rw [Nat.add, ih]
