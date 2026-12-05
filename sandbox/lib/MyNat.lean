-- MyNat: the natural numbers of the Natural Number Game, built from scratch.
import Prelude

inductive MyNat where
  | zero : MyNat
  | succ (n : MyNat) : MyNat

namespace MyNat

def ofNat : Nat → MyNat
  | Nat.zero => zero
  | Nat.succ n => succ (ofNat n)

def add : MyNat → MyNat → MyNat
  | a, zero => a
  | a, succ b => succ (add a b)

def mul : MyNat → MyNat → MyNat
  | _, zero => zero
  | a, succ b => add (mul a b) a

def pow : MyNat → MyNat → MyNat
  | _, zero => succ zero
  | a, succ b => mul (pow a b) a

end MyNat

infixl:65 " + " => MyNat.add
infixl:70 " * " => MyNat.mul
infixr:75 " ^ " => MyNat.pow

namespace MyNat

theorem add_zero (a : MyNat) : a + 0 = a := rfl
theorem add_succ (a b : MyNat) : a + succ b = succ (a + b) := rfl
theorem mul_zero (a : MyNat) : a * 0 = 0 := rfl
theorem mul_succ (a b : MyNat) : a * succ b = a * b + a := rfl
theorem pow_zero (a : MyNat) : a ^ 0 = 1 := rfl
theorem pow_succ (a b : MyNat) : a ^ succ b = a ^ b * a := rfl

theorem succ_eq_add_one (n : MyNat) : succ n = n + 1 := rfl

theorem zero_add (n : MyNat) : 0 + n = n := by
  induction n with
  | zero => rfl
  | succ d hd => rw [add_succ, hd]

theorem succ_add (a b : MyNat) : succ a + b = succ (a + b) := by
  induction b with
  | zero => rfl
  | succ d hd => rw [add_succ, hd, add_succ]

theorem add_comm (a b : MyNat) : a + b = b + a := by
  induction b with
  | zero => rw [zero_add]; rfl
  | succ d hd => rw [add_succ, hd, succ_add]

theorem add_assoc (a b c : MyNat) : a + b + c = a + (b + c) := by
  induction c with
  | zero => rfl
  | succ d hd => rw [add_succ, add_succ, add_succ, hd]

theorem succ_inj {a b : MyNat} (h : succ a = succ b) : a = b := by
  cases h
  rfl

theorem zero_ne_succ (a : MyNat) : 0 ≠ succ a := by
  intro h
  contradiction

def le (a b : MyNat) : Prop := ∃ c, b = a + c
infix:50 " ≤ " => MyNat.le

theorem le_refl (x : MyNat) : x ≤ x := ⟨0, rfl⟩

end MyNat
