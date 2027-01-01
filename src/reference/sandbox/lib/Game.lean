-- Game: what the Natural Number Game begins with. Its worlds are the files of the folder Levels.
-- After import Game, rw and use do not try rfl at the end, as in the game.
import MyNat
namespace MyNat

theorem one_eq_succ_zero : 1 = succ 0 := rfl
theorem two_eq_succ_one : 2 = succ 1 := rfl
theorem three_eq_succ_two : 3 = succ 2 := rfl
theorem four_eq_succ_three : 4 = succ 3 := rfl

def pred : MyNat → MyNat
  | zero => 37
  | succ n => n
theorem pred_succ (n : MyNat) : pred (succ n) = n := rfl

def is_zero : MyNat → Prop
  | zero => True
  | succ _ => False
theorem is_zero_zero : is_zero 0 = True := rfl
theorem is_zero_succ (n : MyNat) : is_zero (succ n) = False := rfl

def lt (a b : MyNat) : Prop := succ a ≤ b
infix:50 " < " => MyNat.lt

def dvd (a b : MyNat) : Prop := ∃ c, b = a * c
infix:50 " ∣ " => MyNat.dvd

def fact : MyNat → MyNat
  | zero => 1
  | succ n => succ n * fact n
theorem fact_zero : fact 0 = 1 := rfl
theorem fact_succ (n : MyNat) : fact (succ n) = succ n * fact n := rfl

def prime (p : MyNat) : Prop := 2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p

-- strong_induction uses this
theorem strong_aux (P : MyNat → Prop) (h : ∀ n : MyNat, (∀ m : MyNat, m < n → P m) → P n) (n : MyNat) : ∀ m : MyNat, m < n → P m := by
  induction n with
  | zero =>
    intro m hm
    cases hm with
    | intro c hc =>
      cases c with
      | zero => contradiction
      | succ d => contradiction
  | succ d hd =>
    intro m hm
    cases hm with
    | intro c hc =>
      cases c with
      | zero =>
        have e : d = m := succ_inj d m hc
        rw [← e]
        exact h d hd
      | succ c =>
        have e : d = succ m + c := succ_inj d (succ m + c) hc
        exact hd m ⟨c, e⟩
theorem strong_rec {P : MyNat → Prop} (n : MyNat) (ind : ∀ n : MyNat, (∀ m : MyNat, m < n → P m) → P n) : P n :=
  ind n (strong_aux P ind n)

end MyNat
