import Nat
universe u
structure Point where
  x : Nat
  y : Nat
def Point.swap (p : Point) : Point := ⟨p.y, p.x⟩
#reduce (Point.swap ⟨1, 2⟩).x
theorem swap_swap (p : Point) : p.swap.swap = p := rfl
def id' {α : Sort u} (a : α) : α := a
#check @id'
inductive Tree where
  | node : List Tree → Tree
#check @Tree.rec_1
theorem le_test (n : Nat) (h : n ≤ 0) : n = 0 := by
  cases h
  rfl
theorem inj_test (a b : Nat) (h : Nat.succ a = Nat.succ b) : a = b := by
  injection h with h2
  exact h2
theorem le_trans' {a b c : Nat} (h1 : a ≤ b) (h2 : b ≤ c) : a ≤ c := by
  induction h2 with
  | refl => exact h1
  | step h ih => exact Nat.le.step ih
def len {α : Type u} : List α → Nat
  | List.nil => 0
  | List.cons _ t => len t + 1
#eval len (List.cons 1 (List.cons 2 List.nil))
def fib : Nat → Nat
  | 0 => 1
  | 1 => 1
  | n + 2 => fib n + fib (n + 1)
#eval fib 10
theorem quot_ok (r : Nat → Nat → Prop) (a : Nat) : Quot.lift (fun x => x) (fun _ _ _ => sorry) (Quot.mk r a) = a := rfl
