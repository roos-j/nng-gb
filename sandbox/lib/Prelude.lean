-- Prelude: the basic types and logic every sandbox file starts from.
-- (Written for the Game Boy sandbox; names follow Lean 4 core.)
universe u v w

inductive True : Prop where
  | intro : True

inductive False : Prop

def Not (a : Prop) : Prop := a → False
prefix:max "¬" => Not

def False.elim {C : Sort u} (h : False) : C := False.rec (motive := fun _ => C) h

def absurd {a : Prop} {b : Sort v} (h₁ : a) (h₂ : ¬a) : b := False.elim (h₂ h₁)

inductive Eq {α : Sort u} : α → α → Prop where
  | refl (a : α) : Eq a a
infix:50 " = " => Eq

theorem rfl {α : Sort u} {a : α} : a = a := Eq.refl a

theorem Eq.symm {α : Sort u} {a b : α} (h : a = b) : b = a :=
  Eq.rec (motive := fun x _ => x = a) rfl h

theorem Eq.trans {α : Sort u} {a b c : α} (h₁ : a = b) (h₂ : b = c) : a = c :=
  Eq.rec (motive := fun x _ => a = x) h₁ h₂

theorem congrArg {α : Sort u} {β : Sort v} {a₁ a₂ : α} (f : α → β) (h : a₁ = a₂) : f a₁ = f a₂ :=
  Eq.rec (motive := fun x _ => f a₁ = f x) rfl h

def Eq.mpr {α β : Sort u} (h : α = β) (b : β) : α :=
  Eq.rec (motive := fun x _ => x) b (Eq.symm h)

def Eq.mp {α β : Sort u} (h : α = β) (a : α) : β :=
  Eq.rec (motive := fun x _ => x) a h

def Ne {α : Sort u} (a b : α) : Prop := ¬(a = b)
infix:50 " ≠ " => Ne

theorem Ne.symm {α : Sort u} {a b : α} (h : a ≠ b) : b ≠ a := fun h' => h (Eq.symm h')

inductive HEq {α : Sort u} (a : α) : {β : Sort u} → β → Prop where
  | refl : HEq a a

structure And (a b : Prop) : Prop where
  intro ::
  left : a
  right : b
infixr:35 " ∧ " => And

inductive Or (a b : Prop) : Prop where
  | inl (h : a) : Or a b
  | inr (h : b) : Or a b
infixr:30 " ∨ " => Or

structure Iff (a b : Prop) : Prop where
  intro ::
  mp : a → b
  mpr : b → a
infix:20 " ↔ " => Iff

theorem Iff.refl (a : Prop) : a ↔ a := ⟨fun h => h, fun h => h⟩
theorem Iff.symm {a b : Prop} (h : a ↔ b) : b ↔ a := ⟨h.mpr, h.mp⟩

inductive Exists {α : Sort u} (p : α → Prop) : Prop where
  | intro (w : α) (h : p w) : Exists p

axiom propext {a b : Prop} : (a ↔ b) → a = b
axiom sorryAx (α : Sort u) : α

inductive PUnit : Sort u where
  | unit : PUnit

structure PProd (α : Sort u) (β : Sort v) where
  fst : α
  snd : β

structure Prod (α : Type u) (β : Type v) where
  fst : α
  snd : β

inductive Bool : Type where
  | false : Bool
  | true : Bool

inductive Nat : Type where
  | zero : Nat
  | succ (n : Nat) : Nat

namespace Nat

def add : Nat → Nat → Nat
  | n, zero => n
  | n, succ m => succ (add n m)

def mul : Nat → Nat → Nat
  | _, zero => zero
  | n, succ m => add (mul n m) n

def pow : Nat → Nat → Nat
  | _, zero => succ zero
  | n, succ m => mul (pow n m) n

def pred : Nat → Nat
  | zero => zero
  | succ n => n

def sub : Nat → Nat → Nat
  | n, zero => n
  | n, succ m => pred (sub n m)

def beq : Nat → Nat → Bool
  | zero, zero => Bool.true
  | zero, succ _ => Bool.false
  | succ _, zero => Bool.false
  | succ n, succ m => beq n m

def ble : Nat → Nat → Bool
  | zero, _ => Bool.true
  | succ _, zero => Bool.false
  | succ n, succ m => ble n m

-- division and remainder by repeated subtraction, with the dividend as fuel

-- division and remainder by repeated subtraction, with the dividend as fuel
def divAux : Nat → Nat → Nat → Nat
  | zero, _, _ => zero
  | succ fuel, x, y =>
    match ble y x with
    | Bool.true => match y with
      | zero => zero
      | succ _ => succ (divAux fuel (sub x y) y)
    | Bool.false => zero

def div (x y : Nat) : Nat := divAux x x y

def mod (x y : Nat) : Nat := sub x (mul (div x y) y)

end Nat

infixl:65 " + " => Nat.add
infixl:65 " - " => Nat.sub
infixl:70 " * " => Nat.mul
infixl:70 " / " => Nat.div
infixl:70 " % " => Nat.mod
infixr:75 " ^ " => Nat.pow

inductive Nat.le (n : Nat) : Nat → Prop where
  | refl : Nat.le n n
  | step {m : Nat} : Nat.le n m → Nat.le n (Nat.succ m)

def Nat.lt (n m : Nat) : Prop := Nat.le (n + 1) m
infix:50 " ≤ " => Nat.le
infix:50 " < " => Nat.lt
def GE.ge (a b : Nat) : Prop := b ≤ a
infix:50 " ≥ " => GE.ge

inductive List (α : Type u) where
  | nil : List α
  | cons (head : α) (tail : List α) : List α

inductive Option (α : Type u) where
  | none : Option α
  | some (val : α) : Option α
init_quot
