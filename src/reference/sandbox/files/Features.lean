import Algorithm
open MyNat
#check Quot.sound
#eval 2 ^ 100
#reduce fun (n : Nat) => n + 1
structure Point where
  x : Nat
  y : Nat
def Point.swap (p : Point) : Point := ⟨p.y, p.x⟩
#eval (Point.swap ⟨1, 2⟩).x
inductive Tree where
  | leaf : Tree
  | node : Tree → Tree → Tree
def size : Tree → Nat
  | Tree.leaf => 1
  | Tree.node l r => size l + size r
universe u
def pick {α : Sort u} (b : Bool) (x y : α) : α := match b with
  | Bool.true => x
  | Bool.false => y
namespace Demo
def double (n : Nat) : Nat := let m := n; m + m
prefix:80 "⋆" => double
#eval ⋆21
end Demo
axiom oops : False
theorem wrong : 1 = 2 := False.elim oops
#print axioms wrong
section
variable (p q : Prop) (a b c : MyNat)
example (h : p → q) (k : p) : q := by
  apply h at k
  exact k
example (h : p) : p := by
  revert h
  change p → p
  intro h
  apply h
example : p → True := by
  intros
  show True
  trivial
example (h : p) (k : q) : p ∧ q := by
  constructor
  case left => assumption
  refine k
example (h : p ∨ q) : q ∨ p := by
  cases h with
  | inl h => right; exact h
  | inr h => left; exact h
example : ∃ x y : MyNat, x = y := by
  use 2
  exists 2
example (h : False) : p := by
  exfalso
  exact h
example (h : p) (k : ¬p) : q := by contradiction
example (h : ¬q → ¬p) (k : p) : q := by
  contrapose k
  exact h k
example : p ∨ ¬p := by
  by_cases h : p <;> tauto
example (h : a = b) (k : a = c) : c = b := by
  rw [h] at k
  symm
  exact k
example (h : a = b) : b + b = a + b := by
  nth_rewrite 1 [← h]
  rfl
example : a + 0 + 0 = a := by
  repeat rw [add_zero]
  rfl
example (h : a + 0 = b) : a = b := by
  simp at h
  exact h
example (h : a = b) : b = a := by simp [h]
example : a + (b + c) = c + (b + a) := by simp_add
example : (57 : MyNat) = 3 * 19 := by decide
example : 0 + a = a := by
  induction a generalizing b with n ih
  · first | contradiction | rfl
  rewrite [add_succ, ih b]
  try contradiction
  rfl
example : a = a := by
  strong_induction a with n ih
  rfl
example (h : ∀ x : MyNat, x = b) : a = b := by
  have k := h c
  clear k
  specialize h a
  exact h
example (h : succ a = succ b) : a = b := by injection h
example : Demo.double 2 = 4 := by
  unfold Demo.double
  rfl
example : p := by sorry
end
