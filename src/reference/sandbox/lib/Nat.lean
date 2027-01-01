-- Nat: arithmetic facts, proved from the definitions in the prelude.
import Prelude

namespace Nat

theorem add_zero (n : Nat) : n + 0 = n := rfl
theorem add_succ (n m : Nat) : n + succ m = succ (n + m) := rfl

theorem zero_add (n : Nat) : 0 + n = n := by
  induction n with
  | zero => rfl
  | succ k ih => rw [add_succ, ih]

theorem succ_add (a b : Nat) : succ a + b = succ (a + b) := by
  induction b with
  | zero => rfl
  | succ k ih => rw [add_succ, ih, add_succ]

theorem add_comm (a b : Nat) : a + b = b + a := by
  induction b with
  | zero => rw [zero_add]; rfl
  | succ k ih => rw [add_succ, ih, succ_add]

theorem add_assoc (a b c : Nat) : a + b + c = a + (b + c) := by
  induction c with
  | zero => rfl
  | succ k ih => rw [add_succ, ih, add_succ, add_succ]

theorem succ_ne_zero (n : Nat) : succ n ≠ 0 := by
  intro h
  contradiction

theorem succ_inj {a b : Nat} (h : succ a = succ b) : a = b := by
  cases h
  rfl

theorem mul_zero (n : Nat) : n * 0 = 0 := rfl
theorem mul_succ (n m : Nat) : n * succ m = n * m + n := rfl

theorem le_refl (n : Nat) : n ≤ n := Nat.le.refl
theorem le_succ (n : Nat) : n ≤ succ n := Nat.le.step Nat.le.refl

end Nat
