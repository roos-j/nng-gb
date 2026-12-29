-- Prelude: the basic types and logic every sandbox file starts from.
-- (Written for the Game Boy sandbox; names follow Lean 4 core.)
universe u v w

inductive True : Prop where
  | intro : True
theorem trivial : True := True.intro

inductive False : Prop

def Not (a : Prop) : Prop := a → False
prefix:40 "¬" => Not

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
theorem Iff.rfl {a : Prop} : a ↔ a := Iff.refl a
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
def GT.gt (a b : Nat) : Prop := b < a
infix:50 " > " => GT.gt

inductive List (α : Type u) where
  | nil : List α
  | cons (head : α) (tail : List α) : List α

inductive Option (α : Type u) where
  | none : Option α
  | some (val : α) : Option α
init_quot

-- Lean's three axioms are propext (above), Quot.sound and Classical.choice.
axiom Quot.sound {α : Sort u} {r : α → α → Prop} {a b : α} : r a b → Quot.mk r a = Quot.mk r b

inductive Nonempty (α : Sort u) : Prop where
  | intro (val : α) : Nonempty α

axiom Classical.choice {α : Sort u} : Nonempty α → α

theorem funext {α : Sort u} {β : Sort v} {f g : α → β} (h : ∀ x, f x = g x) : f = g :=
  congrArg (fun (q : Quot (fun (f g : α → β) => ∀ x, f x = g x)) (x : α) => Quot.lift (fun (f : α → β) => f x) (fun (a b : α → β) (hab : ∀ x, a x = b x) => hab x) q)
    (Quot.sound (r := fun (f g : α → β) => ∀ x, f x = g x) h)

structure Subtype {α : Sort u} (p : α → Prop) where
  val : α
  property : p val

theorem congr {α : Sort u} {β : Sort v} {f₁ f₂ : α → β} {a₁ a₂ : α} (h₁ : f₁ = f₂) (h₂ : a₁ = a₂) : f₁ a₁ = f₂ a₂ :=
  Eq.trans (congrArg (fun f => f a₁) h₁) (congrArg f₂ h₂)

namespace Classical

theorem nonempty_of_exists {α : Sort u} {p : α → Prop} (h : ∃ x, p x) : Nonempty (Subtype p) := by
  cases h with
  | intro w hw => exact Nonempty.intro (Subtype.mk w hw)

def choose {α : Sort u} {p : α → Prop} (h : ∃ x, p x) : α := (choice (nonempty_of_exists h)).val

theorem choose_spec {α : Sort u} {p : α → Prop} (h : ∃ x, p x) : p (choose h) := (choice (nonempty_of_exists h)).property

-- the excluded middle, from the three axioms (Diaconescu)
theorem em_aux (p : Prop) (U V : Prop → Prop) (hUV : p → U = V) (exU : ∃ x, U x) (exV : ∃ x, V x)
    (hu : choose exU = True ∨ p) (hv : choose exV = False ∨ p) : p ∨ ¬p := by
  cases hu with
  | inr hp => exact Or.inl hp
  | inl hu =>
    cases hv with
    | inr hp => exact Or.inl hp
    | inl hv =>
      right
      intro hp
      have h1 : choose exU = choose exV := by
        have h2 := hUV hp
        cases h2
        rfl
      rw [hu, hv] at h1
      exact Eq.mp h1 True.intro

theorem em (p : Prop) : p ∨ ¬p :=
  em_aux p (fun x => x = True ∨ p) (fun x => x = False ∨ p)
    (fun hp => funext (fun x => propext ⟨fun _ => Or.inr hp, fun _ => Or.inr hp⟩))
    ⟨True, Or.inl rfl⟩ ⟨False, Or.inl rfl⟩
    (choose_spec (p := fun x => x = True ∨ p) ⟨True, Or.inl rfl⟩)
    (choose_spec (p := fun x => x = False ∨ p) ⟨False, Or.inl rfl⟩)

theorem byContradiction {p : Prop} (h : ¬p → False) : p := by
  cases em p with
  | inl hp => exact hp
  | inr hn => exact False.elim (h hn)

end Classical

-- what the tactics tauto, by_cases and simp build their proofs from
theorem Or.elim {a b c : Prop} (h : a ∨ b) (left : a → c) (right : b → c) : c := by
  cases h with
  | inl h => exact left h
  | inr h => exact right h
theorem Tauto.imp {a b c : Prop} (h : a → b) (left : ¬a → c) (right : b → c) : c :=
  Or.elim (Classical.em a) (fun ha => right (h ha)) left
theorem Tauto.not_and {a b c : Prop} (h : ¬(a ∧ b)) (left : ¬a → c) (right : ¬b → c) : c :=
  Or.elim (Classical.em a) (fun ha => right (fun hb => h ⟨ha, hb⟩)) left
theorem Tauto.not_imp {a b : Prop} (h : ¬(a → b)) : a := Classical.byContradiction (fun hn => h (fun ha => False.elim (hn ha)))
theorem of_eq_true {p : Prop} (h : p = True) : p := Eq.mpr h True.intro
theorem eq_true {p : Prop} (h : p) : p = True := propext ⟨fun _ => True.intro, fun _ => h⟩
theorem eq_false {p : Prop} (h : ¬p) : p = False := propext ⟨h, fun hf => False.elim hf⟩
theorem eq_self {α : Sort u} (a : α) : (a = a) = True := eq_true rfl
theorem and_true (p : Prop) : (p ∧ True) = p := propext ⟨fun h => h.left, fun h => ⟨h, True.intro⟩⟩
theorem true_and (p : Prop) : (True ∧ p) = p := propext ⟨fun h => h.right, fun h => ⟨True.intro, h⟩⟩
theorem and_false (p : Prop) : (p ∧ False) = False := eq_false (fun h => h.right)
theorem false_and (p : Prop) : (False ∧ p) = False := eq_false (fun h => h.left)
theorem or_true (p : Prop) : (p ∨ True) = True := eq_true (Or.inr True.intro)
theorem true_or (p : Prop) : (True ∨ p) = True := eq_true (Or.inl True.intro)
theorem or_false (p : Prop) : (p ∨ False) = p := propext ⟨fun h => Or.elim h (fun h => h) False.elim, Or.inl⟩
theorem false_or (p : Prop) : (False ∨ p) = p := propext ⟨fun h => Or.elim h False.elim (fun h => h), Or.inr⟩
theorem not_true : (¬True) = False := eq_false (fun h => h True.intro)
theorem not_false : (¬False) = True := eq_true (fun h => h)
theorem ne_self {α : Sort u} (a : α) : (a ≠ a) = False := eq_false (fun h => h rfl)
theorem Nat.beq_self (n : Nat) : Nat.beq n n = Bool.true := by
  induction n with
  | zero => rfl
  | succ d hd => exact hd
theorem Nat.ne_of_beq (m n : Nat) (h : Nat.beq m n = Bool.false) : m ≠ n := by
  intro e
  cases e
  rw [Nat.beq_self] at h
  contradiction
