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

theorem succ_inj (a b : MyNat) (h : succ a = succ b) : a = b := by
  cases h
  rfl

theorem zero_ne_succ (a : MyNat) : 0 ≠ succ a := by
  intro h
  contradiction

def le (a b : MyNat) : Prop := ∃ c, b = a + c
infix:50 " ≤ " => MyNat.le

-- induction and cases use these, so that one sees 0 and not zero
theorem induction_on {P : MyNat → Prop} (n : MyNat) (zero : P 0) (succ : ∀ d, P d → P (succ d)) : P n := by
  induction n with
  | zero => exact zero
  | succ d hd => exact succ d hd

theorem cases_on {P : MyNat → Prop} (n : MyNat) (zero : P 0) (succ : ∀ d, P (succ d)) : P n := by
  cases n with
  | zero => exact zero
  | succ d => exact succ d

-- calculating with numbers: decide uses these
theorem ofNat_add (m n : Nat) : ofNat m + ofNat n = ofNat (m + n) := by
  induction n with
  | zero => rfl
  | succ d hd => exact congrArg succ hd

theorem ofNat_mul (m n : Nat) : ofNat m * ofNat n = ofNat (m * n) := by
  induction n with
  | zero => rfl
  | succ d hd => exact Eq.trans (congrArg (fun x => x + ofNat m) hd) (ofNat_add (m * d) m)

theorem ofNat_pow (m n : Nat) : ofNat m ^ ofNat n = ofNat (m ^ n) := by
  induction n with
  | zero => rfl
  | succ d hd => exact Eq.trans (congrArg (fun x => x * ofNat m) hd) (ofNat_mul (m ^ d) m)

def toNat : MyNat → Nat
  | zero => Nat.zero
  | succ n => Nat.succ (toNat n)

theorem toNat_ofNat (n : Nat) : toNat (ofNat n) = n := by
  induction n with
  | zero => rfl
  | succ d hd => exact congrArg Nat.succ hd

theorem ofNat_ne (m n : Nat) (h : Nat.beq m n = Bool.false) : ofNat m ≠ ofNat n := by
  intro e
  have e2 := Eq.trans (Eq.symm (toNat_ofNat m)) (Eq.trans (congrArg toNat e) (toNat_ofNat n))
  exact Nat.ne_of_beq m n h e2

end MyNat
